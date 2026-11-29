#include <iostream>
#include <fstream>
#include <string_view>
#include <cstring>
#include <stdint.h>

#include <chrono>

#include "parser.h"

char buffer[20*1024*1024];

int main( int arcgv, char** argv)
{
   IntegrityLog::Parser aParser;

   aParser.clear();

#ifdef _WIN32
   std::ifstream file(R"(C:\Users\necom007\Documents\temp\mer\mev_log_task_dump.txt)", std::ios::in);
   //std::ifstream file(R"(C:\Users\necom007\Documents\Progetti\tool\components\dump_parser\build\Debug\ModB_sysco_all.txt)", std::ios::in);
   const char line_break[2] = {'\n', '\0'};
#else
   std::ifstream file("/media/angelo/Windows7_OS/ANGELO/temp/samples/mev_log_task_dump.txt", std::ios::in);
   const char line_break[3] = {'\r', '\n', '\0'};
#endif

   std::memset( buffer, 0x00, sizeof(buffer));
   file.read( buffer, sizeof(buffer));

   auto start = std::chrono::steady_clock::now();

   std::string_view buffer_view( buffer, sizeof(buffer));

   size_t start_ofs = 0, end_ofs = 0;

   while (end_ofs != std::string_view::npos)
   {
      end_ofs = buffer_view.find(line_break, start_ofs);

      if (end_ofs > start_ofs)
      {
         aParser.parse_line( buffer_view.substr(start_ofs, end_ofs-start_ofs));
      }
      start_ofs = end_ofs + (sizeof(line_break)-1);
   }

   auto stop = std::chrono::steady_clock::now();

   auto duration_us = std::chrono::duration_cast<std::chrono::microseconds>(stop - start).count();
   auto duration_ms = std::chrono::duration_cast<std::chrono::milliseconds>(stop - start).count();

   std::cout << "Wall clock time: " << duration_us << " us (" << duration_ms << " ms)\n";


   const auto& issues = aParser.issues();
   const auto& eventsForProcesses = aParser.eventsLists();

   if (issues.size() == 0)
   {
      std::cout << "No issues found" << std::endl;
   }
   else
   {
      std::cout << "Issues:" << std::endl;
      for (const auto& issue : issues)
      {
         std::cout << " * " << issue << std::endl;
      }
   }

   std::cout << std::endl;
   std::uint32_t sum_of_events = 0u;

   std::cout << "Processes are:" << eventsForProcesses.size() << std::endl;
   for (const auto& entry : eventsForProcesses)
   {
      std::cout << " * " << entry->process.processId << ": " << entry->process.name << std::endl;
      sum_of_events += entry->events.size();
   }

   std::cout << std::endl;

   std::cout << "Parsed " << sum_of_events << " events." << std::endl;
#if 0
   std::cout << "Events:" << std::endl;
   for (const auto& event : events)
   {
      std::cout << " at time " << event.timestamp << ", process " << event.processId << " did: " <<
         (int)event.kind << ", extra data:" << event.extraData1 << "," <<
         event.extraData2 << "," << event.extraData3 << std::endl;
   }
#endif
   std::cout << std::endl;

}

