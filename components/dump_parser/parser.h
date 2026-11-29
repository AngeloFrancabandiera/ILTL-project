#ifndef PARSER2_H
#define PARSER2_H

#include <string>
#include <string_view>
#include <vector>
#include <list>
#include <unordered_map>
#include <cinttypes>
#include <memory>


#include <log_types.h>


namespace IntegrityLog
{
   class Parser
   {
   public:

      Parser();

      ~Parser();

      void clear();

      void parse_line( std::string_view line);

      // parsed processes. Valid after a call to 'parse_line'
      const std::vector<std::unique_ptr<EventsForProcess>>& eventsLists() const {
         return m_events;
      }

      // issues found. Valid after a call to 'parse_line'
      const std::list<std::string>& issues() const {
         return m_issues;
      }

   private:
      int m_line;  // counted by calls to parse_line
      // each entry of this array holds all events for a given process
      std::vector<std::unique_ptr<EventsForProcess>> m_events;
      std::list<std::string> m_issues;

      // associate a process identifier to index of vector m_events
      std::unordered_map< ProcessIdentifier, size_t> m_pid_to_index;

      std::uint64_t m_frequency;
      // first timestamp that is not 0.
      std::uint64_t m_base_timestamp;

      enum ParseState
      {
         STATE_NONE, // no extra data expected in next line
         STATE_ADDING_TASK, // parsed a 'TaskNameRefresh' line
         STATE_CHANGING_TASK_STATE, // parsed a 'ContextSwitch,TaskChange'
         STATE_CHANGING_PARTITION, // parsed a 'ContextSwitch,StartPartition'
         STATE_START_MAJOR_FRAME, // parsed a 'ContextSwitch,StartMajorFrame'
         STATE_INTERRUPT,  // parsed Interrupt
         STATE_SET_CLOCK_TIME,  // parsed SetClockTime
         STATE_SET_CLOCK_ALARM,  // parsed SetClockAlarm
         STATE_SYNCHRONOUS_RECEIVE_CLOCK_ALARM,  // parsed SynchronousReceiveClockAlarm
         STATE_RELEASE_SEMAPHORE,  // parsed ReleaseSemaphore
         STATE_WAIT_FOR_SEMAPHORE,  // parsed WaitForSemaphore
         STATE_CLEAR_CLOCK_ALARM_OVERRUNS,  // parsed ClearClockAlarmOverruns
         STATE_SYNCHRONOUS_SEND,  // parsed SynchronousSend
         STATE_SYNCHRONOUS_RECEIVE,  // parsed SynchronousReceive
         STATE_WRITE_IODEVICE_REGISTER,  // parsed WriteIODeviceRegister
         STATE_READ_IODEVICE_REGISTER,  // parsed ReadIODeviceRegister
      };

      enum ParseState m_state;

      // data for parsing
      EventSample m_current_sample;

      // detect and of process declaration and first real event
      bool m_parsing_processes;

   private:

      void parse_extra_data( std::string_view line, int offset);
      void check_end_of_process_list( void);

      void on_extra_data_adding_task( std::string_view extra_data);
      void on_extra_data_changing_task( std::string_view extra_data);
      void on_extra_data_changing_partition( std::string_view extra_data);
      void on_extra_data_start_major_frame( std::string_view extra_data);
      void on_extra_data_interrupt( std::string_view extra_data);
      void on_extra_data_setClockTime( std::string_view extra_data);
      void on_extra_data_setClockAlarm( std::string_view extra_data);
      void on_extra_data_synchronousReceiveClockAlarm( std::string_view extra_data);
      void on_extra_data_releaseSemaphore( std::string_view extra_data);
      void on_extra_data_waitForSemaphore( std::string_view extra_data);
      void on_extra_data_ClearClockAlarmOverruns( std::string_view extra_data);
      void on_extra_data_SynchronousSend( std::string_view extra_data);
      void on_extra_data_SynchronousReceive( std::string_view extra_data);
      void on_extra_data_WriteIODeviceRegister( std::string_view extra_data);
      void on_extra_data_ReadIODeviceRegister( std::string_view extra_data);
      void on_extra_data_dummy( std::string_view );

      float parse_timestamp( std::string_view timestamp);
      void parse_event( std::string_view line);
      void parse_event_command( std::string_view event_line);
      EventKind parse_status_name( std::string_view new_status);
      ProcessIdentifier parse_process_id( std::string_view process_str);
      void add_issue( const std::string& descr);

      static EventKind event_kind_for_name( std::string_view event_name);
      static ParseState state_for_event_name( std::string_view event_name);
   };
}

#endif // PARSER2_H

