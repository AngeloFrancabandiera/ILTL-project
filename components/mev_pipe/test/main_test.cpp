#include <iostream>

#include "mev_pipe.h"
#include "parser.h"

int main( int arcgv, char** argv)
{
   IntegrityLog::PipeResult res;
   IntegrityLog::MevPipe pipe(R"(C:\Users\necom007\Documents\temp\mer\mev_log_task.mer)");

   res = pipe.convert();

   if (res == IntegrityLog::PIPE_OK)
   {
      std::cout << "Parsed file with " << pipe.issues().size() << " issues." << std::endl
                << "There are " << pipe.eventsLists().size() << " processes logged." << std::endl << std::endl;
   }
   else
   {
      std::cout << "Error parsing file. Code: " << (int)res << std::endl;
   }

   return 0;
}

