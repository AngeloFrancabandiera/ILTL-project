#pragma once

#include "log_types.h"
#include <memory>
#include <vector>
#include <map>

using namespace IntegrityLog;

class TimeLine
{
public:
   TimeLine( const std::vector<std::unique_ptr<EventsForProcess>>& events_for_processes);

   void set_interval( double start, double stop);

   void on_process_list_changed( void);

   void draw( void);

private:
   const std::vector<std::unique_ptr<EventsForProcess>>& m_events_for_processes;

   std::map<IntegrityLog::ProcessIdentifier, int>  m_process_track_LUT;

   double m_start;
   double m_stop;

   float m_margin_left;
   bool m_dragging_margin;
};

