#pragma once

#include <cstdint>
#include <string>
#include <vector>


namespace IntegrityLog
{
   typedef std::uint32_t ProcessIdentifier;


   enum class EventKind : std::int32_t
   {
      NoEvent,
      TaskNameRefresh,
      StatusChange_Pended,
      StatusChange_Ready,
      ContextSwitch_TaskChange,
      ContextSwitch_StartPartition,
      ContextSwitch_StartMajorFrame,
      Interrupt,
      SetClockTime,
      SetClockAlarm,
      SynchronousReceiveClockAlarm,
      ReleaseSemaphore,
      WaitForSemaphore,
      ClearClockAlarmOverruns,
      SynchronousSend,
      SynchronousReceive,
      WriteIODeviceRegister,
      ReadIODeviceRegister,

      LastEvent
   };


   struct EventSample
   {
      float timestamp;
      ProcessIdentifier processId;
      enum EventKind kind;
      uint32_t extraData1;
      uint32_t extraData2;
      uint32_t extraData3;
   };


   struct ProcessDescriptor
   {
      ProcessIdentifier processId;
      std::string name;
   };

   struct EventsForProcess
   {
      std::vector<struct EventSample> events;
      ProcessDescriptor process;
   };

}

