#include "parser.h"


#include <charconv>
#include <array>
#include <ranges>

namespace {

}  // namespace


namespace IntegrityLog
{
   Parser::Parser() :
      m_line(0),
      m_base_timestamp(0u),
      m_state(STATE_NONE),
      m_parsing_processes(true)
   {
   }

   Parser::~Parser()
   {
      m_events.clear();
      m_issues.clear();
   }


   void Parser::clear()
   {
      ProcessDescriptor proc_descr;

      m_events.clear();
      m_issues.clear();

      m_line = 0;
      m_base_timestamp = 0u;
      m_state = STATE_NONE;
      m_parsing_processes = true;

      // use lanes 0-3 for events not related to a process, but to cores
      proc_descr.name = std::string("Core 0 events");
      proc_descr.processId = 0;
      m_events.push_back( std::make_unique<EventsForProcess>(EventsForProcess{ {}, proc_descr}));

      proc_descr.name = std::string("Core 1 events");
      proc_descr.processId = 1;
      m_events.push_back( std::make_unique<EventsForProcess>(EventsForProcess{ {}, proc_descr}));

      proc_descr.name = std::string("Core 2 events");
      proc_descr.processId = 2;
      m_events.push_back( std::make_unique<EventsForProcess>(EventsForProcess{ {}, proc_descr}));

      proc_descr.name = std::string("Core 3 events");
      proc_descr.processId = 3;
      m_events.push_back( std::make_unique<EventsForProcess>(EventsForProcess{ {}, proc_descr}));
   }

   EventKind Parser::event_kind_for_name( std::string_view event_name)
   {
      struct EventNameEntry
      {
         std::string_view key;
         IntegrityLog::EventKind value;
      };

      static constexpr std::array<EventNameEntry, 17> EventNameToEnum_map = {{
         {"TaskNameRefresh", IntegrityLog::EventKind::TaskNameRefresh},
         {"Pended", IntegrityLog::EventKind::StatusChange_Pended},
         {"Ready", IntegrityLog::EventKind::StatusChange_Ready},
         {"TaskChange", IntegrityLog::EventKind::ContextSwitch_TaskChange},
         {"StartPartition", IntegrityLog::EventKind::ContextSwitch_StartPartition},
         {"StartMajorFrame", IntegrityLog::EventKind::ContextSwitch_StartMajorFrame},
         {"Interrupt", IntegrityLog::EventKind::Interrupt},
         {"SetClockTime", IntegrityLog::EventKind::SetClockTime},
         {"SetClockAlarm", IntegrityLog::EventKind::SetClockAlarm},
         {"SynchronousReceiveClockAlarm", IntegrityLog::EventKind::SynchronousReceiveClockAlarm},
         {"ReleaseSemaphore", IntegrityLog::EventKind::ReleaseSemaphore},
         {"WaitForSemaphore", IntegrityLog::EventKind::WaitForSemaphore},
         {"ClearClockAlarmOverruns", IntegrityLog::EventKind::ClearClockAlarmOverruns},
         {"SynchronousSend", IntegrityLog::EventKind::SynchronousSend},
         {"SynchronousReceive", IntegrityLog::EventKind::SynchronousReceive},
         {"WriteIODeviceRegister", IntegrityLog::EventKind::WriteIODeviceRegister},
         {"ReadIODeviceRegister", IntegrityLog::EventKind::ReadIODeviceRegister},
      }};

      auto it = std::ranges::find( EventNameToEnum_map, event_name, &EventNameEntry::key);

      return (it != EventNameToEnum_map.end()) ? it->value : IntegrityLog::EventKind::NoEvent;
   }

   Parser::ParseState Parser::state_for_event_name( std::string_view event_name)
   {
      struct StateForExtraDataEntry
      {
         std::string_view key;
         IntegrityLog::Parser::ParseState value;
      };

      static constexpr std::array<StateForExtraDataEntry, 17> EventNameToState_map = {{
         {"TaskNameRefresh", STATE_ADDING_TASK},
         {"Pended", STATE_NONE},
         {"Ready", STATE_NONE},
         {"TaskChange", STATE_CHANGING_TASK_STATE},
         {"StartPartition", STATE_CHANGING_PARTITION},
         {"StartMajorFrame", STATE_START_MAJOR_FRAME},
         {"Interrupt", STATE_INTERRUPT},
         {"SetClockTime", STATE_SET_CLOCK_TIME},
         {"SetClockAlarm", STATE_SET_CLOCK_ALARM},
         {"SynchronousReceiveClockAlarm", STATE_SYNCHRONOUS_RECEIVE_CLOCK_ALARM},
         {"ReleaseSemaphore", STATE_RELEASE_SEMAPHORE},
         {"WaitForSemaphore", STATE_WAIT_FOR_SEMAPHORE},
         {"ClearClockAlarmOverruns", STATE_CLEAR_CLOCK_ALARM_OVERRUNS},
         {"SynchronousSend", STATE_SYNCHRONOUS_SEND},
         {"SynchronousReceive", STATE_SYNCHRONOUS_RECEIVE},
         {"WriteIODeviceRegister", STATE_WRITE_IODEVICE_REGISTER},
         {"ReadIODeviceRegister", STATE_READ_IODEVICE_REGISTER},
      }};

      auto entry = std::ranges::find( EventNameToState_map, event_name, &StateForExtraDataEntry::key);

      return (entry != EventNameToState_map.end()) ? entry->value : STATE_NONE;
   }


   void Parser::parse_line( std::string_view line)
   {
      m_line++;

      if (!line.empty())
      {
         if (((line[0] >= '0') && (line[0] <= '9')) ||
            ((line[0] >= 'a') && (line[0] <= 'f')))
         {
            // assume a timestamp for an event starts here
            parse_event( line);
         }
         else if (line.starts_with("\tExtra Data: "))
         {
            parse_extra_data( line, 13);
         }
         else if (line.starts_with("Target Frequency: 0x"))
         {
            std::from_chars( &line[29], &line[29+7], m_frequency,16);
         }
      }
   }


   void Parser::parse_event( std::string_view line)
   {
      const int ProcessIdOffset = 8+1+8+1;  // include underscore and comma
      m_current_sample.timestamp = parse_timestamp( line);
      auto [ptr, ec] = std::from_chars( line.data() + ProcessIdOffset,
                                        line.data() + line.size(),
                                        m_current_sample.processId,
                                        16);

      if (ec == std::errc{})
      {
         // ptr is a const char* that points after the parsed timestamp.
         // Skip next char that is a comma
         std::string_view event_line(ptr+1, line.data() + line.size() - (ptr+1));
         parse_event_command( event_line);
      }
      else
      {
         add_issue(std::string("Syntax error in line: ") + std::to_string(m_line));
      }
   }


   void Parser::parse_event_command( std::string_view event_line)
   {
      size_t start_ofs = 0;
      size_t end_ofs = event_line.find(',');

      std::string_view event_type_name = event_line.substr( start_ofs, end_ofs - start_ofs);

      start_ofs = end_ofs + 1;
      end_ofs = event_line.find(',', start_ofs);

      std::string_view event_name = event_line.substr(start_ofs);

      m_current_sample.kind = event_kind_for_name( event_name);
      m_state = state_for_event_name( event_name);

      check_end_of_process_list();

      if (m_current_sample.kind == EventKind::NoEvent)
      {
         // try with event type
         m_current_sample.kind = event_kind_for_name( event_type_name);
         m_state = state_for_event_name( event_type_name);

         if (m_current_sample.kind == EventKind::NoEvent)
         {
            add_issue(std::string("Invalid event: ") +
                      std::string(event_type_name) + "," +
                      std::string(event_name));
         }
      }
      else if (m_state == STATE_NONE)
      {
         // this event has no extra data
         size_t lane = m_pid_to_index.at( m_current_sample.processId);
         m_events[lane]->events.push_back( m_current_sample);
      }
      else
      {
         // event will be added after parsing extra data
      }
   }


   float Parser::parse_timestamp( std::string_view timestamp)
   {
      size_t pos_underscore = timestamp.find('_');

      std::uint64_t hi_digits = 0u;
      std::uint64_t low_digits = 0u;

      // convert higher digits 'in hi_digits'
      std::from_chars( timestamp.data(), timestamp.data() + pos_underscore, hi_digits, 16);
      // convert lower digits in 'low_digits'
      std::from_chars(timestamp.data() + pos_underscore + 1, timestamp.data() + timestamp.size(), low_digits, 16);

      std::uint64_t total_ticks = (hi_digits << 32) | low_digits;

      if (m_base_timestamp == 0u)
      {
         m_base_timestamp = total_ticks;
      }

      total_ticks -= m_base_timestamp;

      // ticks to second
      return static_cast<float>(total_ticks) / static_cast<float>(m_frequency);
   }


   void Parser::add_issue( const std::string& descr)
   {
      std::string message;
      message = "line " + std::to_string(m_line) + ": " + descr;
      m_issues.push_back( std::move(message));
   }

   void Parser::parse_extra_data( std::string_view line, int offset)
   {
      struct CallbackForStateEntry
      {
         ParseState key;
         void (Parser::*callback)(std::string_view);
      };

      static constexpr std::array<CallbackForStateEntry, 16> CallbackForState_map = {{
         {STATE_NONE, &Parser::on_extra_data_dummy},
         {STATE_ADDING_TASK, &Parser::on_extra_data_adding_task},
         {STATE_CHANGING_TASK_STATE, &Parser::on_extra_data_changing_task},
         {STATE_CHANGING_PARTITION, &Parser::on_extra_data_changing_partition},
         {STATE_START_MAJOR_FRAME, &Parser::on_extra_data_start_major_frame},
         {STATE_INTERRUPT, &Parser::on_extra_data_interrupt},
         {STATE_SET_CLOCK_TIME, &Parser::on_extra_data_setClockTime},
         {STATE_SET_CLOCK_ALARM, &Parser::on_extra_data_setClockAlarm},
         {STATE_SYNCHRONOUS_RECEIVE_CLOCK_ALARM, &Parser::on_extra_data_synchronousReceiveClockAlarm},
         {STATE_RELEASE_SEMAPHORE, &Parser::on_extra_data_releaseSemaphore},
         {STATE_WAIT_FOR_SEMAPHORE, &Parser::on_extra_data_waitForSemaphore},
         {STATE_CLEAR_CLOCK_ALARM_OVERRUNS, &Parser::on_extra_data_ClearClockAlarmOverruns},
         {STATE_SYNCHRONOUS_SEND, &Parser::on_extra_data_SynchronousSend},
         {STATE_SYNCHRONOUS_RECEIVE, &Parser::on_extra_data_SynchronousReceive},
         {STATE_WRITE_IODEVICE_REGISTER, &Parser::on_extra_data_WriteIODeviceRegister},
         {STATE_READ_IODEVICE_REGISTER, &Parser::on_extra_data_ReadIODeviceRegister},
      }};

      m_current_sample.extraData1 = 0ul;
      m_current_sample.extraData2 = 0ul;
      m_current_sample.extraData3 = 0ul;

      std::string_view extra_data( line.data() + offset, line.data() + line.size());

      auto entry = std::ranges::find( CallbackForState_map, m_state, &CallbackForStateEntry::key);

      if (entry != CallbackForState_map.end())
      {
         (this->*entry->callback)(extra_data);
      }
   }

   void Parser::on_extra_data_dummy( std::string_view )
   {
   }

   void Parser::on_extra_data_adding_task( std::string_view extra_data)
   {
      std::string_view task_name( extra_data.data() + 3, extra_data.data() + extra_data.length());
      // given task name and process ID, add a new entry to vector m_events
      ProcessDescriptor proc_descr = {m_current_sample.processId, std::string(task_name)};
      m_events.push_back(
            std::make_unique<EventsForProcess>(EventsForProcess{ {}, proc_descr}));
   }

   void Parser::on_extra_data_changing_task( std::string_view extra_data)
   {
      std::from_chars( extra_data.data() + 7, extra_data.data() + 8, m_current_sample.extraData1, 10);
      size_t lane = m_pid_to_index.at( m_current_sample.processId);
      m_events[lane]->events.push_back( m_current_sample);
   }

   void Parser::on_extra_data_changing_partition( std::string_view )
   {
      // extra data is present but useless
      size_t lane = m_pid_to_index.at( m_current_sample.processId);
      m_events[lane]->events.push_back( m_current_sample);
   }

   void Parser::on_extra_data_start_major_frame( std::string_view )
   {
      // extra data is present but useless
      size_t lane = m_pid_to_index.at( m_current_sample.processId);
      m_events[lane]->events.push_back( m_current_sample);
   }

   void Parser::on_extra_data_interrupt( std::string_view )
   {
      // _TODO  event name has a parameter !!
      size_t lane = m_pid_to_index.at( m_current_sample.processId);
      m_events[lane]->events.push_back( m_current_sample);
   }

   void Parser::on_extra_data_setClockTime( std::string_view extra_data)
   {
      size_t clock_id_offset = extra_data.find("TheClock=0x");

      if (clock_id_offset != std::string_view::npos)
      {
         std::from_chars( extra_data.data() + clock_id_offset+11,
                          extra_data.data() + extra_data.length(),
                          m_current_sample.extraData1, 16 );

         size_t lane = m_pid_to_index.at( m_current_sample.processId);
         m_events[lane]->events.push_back( m_current_sample);
      }
   }

   void Parser::on_extra_data_setClockAlarm( std::string_view extra_data)
   {
      size_t clock_id_offset = extra_data.find("TheClock=0x");

      if (clock_id_offset != std::string_view::npos)
      {
         std::from_chars( extra_data.data() + clock_id_offset+11,
                          extra_data.data() + extra_data.length(),
                          m_current_sample.extraData1, 16 );

         size_t lane = m_pid_to_index.at( m_current_sample.processId);
         m_events[lane]->events.push_back( m_current_sample);
      }
   }

   void Parser::on_extra_data_synchronousReceiveClockAlarm( std::string_view extra_data)
   {
      size_t clock_id_offset = extra_data.find("TheClock=0x");

      if (clock_id_offset != std::string_view::npos)
      {
         std::from_chars( extra_data.data() + clock_id_offset+11,
                          extra_data.data() + extra_data.length(),
                          m_current_sample.extraData1, 16 );

         size_t lane = m_pid_to_index.at( m_current_sample.processId);
         m_events[lane]->events.push_back( m_current_sample);
      }
   }

   void Parser::on_extra_data_releaseSemaphore( std::string_view extra_data)
   {
      size_t semaphore_id_offset = extra_data.find("TheSemaphore=0x");

      if (semaphore_id_offset != std::string_view::npos)
      {
         std::from_chars( extra_data.data() + semaphore_id_offset+15,
                          extra_data.data() + extra_data.length(),
                          m_current_sample.extraData1, 16 );

         size_t lane = m_pid_to_index.at( m_current_sample.processId);
         m_events[lane]->events.push_back( m_current_sample);
      }
   }

   void Parser::on_extra_data_waitForSemaphore( std::string_view extra_data)
   {
      size_t semaphore_id_offset = extra_data.find("TheSemaphore=0x");

      if (semaphore_id_offset != std::string_view::npos)
      {
         std::from_chars( extra_data.data() + semaphore_id_offset+15,
                          extra_data.data() + extra_data.length(),
                          m_current_sample.extraData1, 16 );

         size_t lane = m_pid_to_index.at( m_current_sample.processId);
         m_events[lane]->events.push_back( m_current_sample);
      }
   }

   void Parser::on_extra_data_ClearClockAlarmOverruns( std::string_view extra_data)
   {
      size_t clock_id_offset = extra_data.find("TheClock=0x");

      if (clock_id_offset != std::string_view::npos)
      {
         std::from_chars( extra_data.data() + clock_id_offset+11,
                          extra_data.data() + extra_data.length(),
                          m_current_sample.extraData1, 16 );

         size_t lane = m_pid_to_index.at( m_current_sample.processId);
         m_events[lane]->events.push_back( m_current_sample);
      }
   }

   void Parser::on_extra_data_SynchronousSend( std::string_view extra_data)
   {
      size_t connection_id_offset = extra_data.find("TheConnection=0x");

      if (connection_id_offset != std::string_view::npos)
      {
         std::from_chars( extra_data.data() + connection_id_offset+16,
                          extra_data.data() + extra_data.length(),
                          m_current_sample.extraData1, 16 );

         size_t lane = m_pid_to_index.at( m_current_sample.processId);
         m_events[lane]->events.push_back( m_current_sample);
      }
   }

   void Parser::on_extra_data_SynchronousReceive( std::string_view extra_data)
   {
      size_t connection_id_offset = extra_data.find("TheConnection=0x");

      if (connection_id_offset != std::string_view::npos)
      {
         std::from_chars( extra_data.data() + connection_id_offset+16,
                          extra_data.data() + extra_data.length(),
                          m_current_sample.extraData1, 16 );

         size_t lane = m_pid_to_index.at( m_current_sample.processId);
         m_events[lane]->events.push_back( m_current_sample);
      }
   }

   void Parser::on_extra_data_WriteIODeviceRegister( std::string_view extra_data)
   {
      size_t iodev_offset = extra_data.find("TheIODevice=0x");
      size_t reg_num_offset = extra_data.find("RegisterNumber=0x", iodev_offset + 14);
      size_t reg_value_offset = extra_data.find("RegisterValue=0x", reg_num_offset + 17);

      if (reg_value_offset != std::string_view::npos)
      {
         std::from_chars( extra_data.data() + iodev_offset + 14,
                          extra_data.data() + extra_data.length(),
                          m_current_sample.extraData1, 16 );

         std::from_chars( extra_data.data() + reg_num_offset + 17,
                          extra_data.data() + extra_data.length(),
                          m_current_sample.extraData2, 16 );

         std::from_chars( extra_data.data() + reg_value_offset + 16,
                          extra_data.data() + extra_data.length(),
                          m_current_sample.extraData3, 16 );

         size_t lane = m_pid_to_index.at( m_current_sample.processId);
         m_events[lane]->events.push_back( m_current_sample);
      }
   }

   void Parser::on_extra_data_ReadIODeviceRegister( std::string_view extra_data)
   {
      size_t iodev_offset = extra_data.find("TheIODevice=0x");
      size_t reg_num_offset = extra_data.find("RegisterNumber=0x", iodev_offset + 14);

      if (reg_num_offset != std::string_view::npos)
      {
         std::from_chars( extra_data.data() + iodev_offset + 14,
                          extra_data.data() + extra_data.length(),
                          m_current_sample.extraData1, 16 );

         std::from_chars( extra_data.data() + reg_num_offset + 17,
                          extra_data.data() + extra_data.length(),
                          m_current_sample.extraData2, 16 );

         size_t lane = m_pid_to_index.at( m_current_sample.processId);
         m_events[lane]->events.push_back( m_current_sample);
      }
   }


   EventKind Parser::parse_status_name( std::string_view new_status)
   {
      EventKind kind = EventKind::NoEvent;

      if (new_status.find("Pended") != std::string_view::npos)
      {
         kind = EventKind::StatusChange_Pended;
      }
      else if (new_status.find("Ready") != std::string_view::npos)
      {
         kind = EventKind::StatusChange_Ready;
      }
      else
      {
         // This should never happen
         add_issue("StatusChange to unknown state: " + std::string(new_status));
      }

      return kind;
   }

   ProcessIdentifier Parser::parse_process_id( std::string_view process_str)
   {
      ProcessIdentifier process_id = 0u;
      const char* from = process_str.data();

      // extract process identifier value
      std::from_chars( from, from + 8, process_id, 16);

      return process_id;
   }

   void Parser::check_end_of_process_list( void)
   {
      if ((m_parsing_processes == true) &&
          (m_current_sample.kind > EventKind::TaskNameRefresh))
      {
         // this is the first event with timestamp not zero
         m_parsing_processes = false;

         size_t lane = 0u;

         m_pid_to_index.reserve( m_events.size());

         for (const auto& event : m_events)
         {
            m_pid_to_index.emplace( event->process.processId, lane);
            lane++;
         }
      }
   }

}  // namespace IntegrityLog

