#include "mev_pipe.h"
#include "parser.h"

#include <array>


namespace IntegrityLog
{
   MevPipe::MevPipe( const std::string& mev_path) :
      m_mev_path(mev_path),
      m_parser(nullptr)
   {
   }

   PipeResult MevPipe::convert( void)
   {
      std::array<char, 4096> buffer;
      std::string line_buffer;
      PipeResult res = PIPE_OK;

      m_parser = std::make_unique<Parser>();

      std::string command = std::string(R"(C:\GHS\comp_201654\gdump.exe  )") + m_mev_path;

      FILE* pipe = _popen(command.c_str(), "r");
      if (!pipe)
      {
         res = PIPE_GDUMP_NOT_FOUND;
      }

      while ((res == PIPE_OK) &&
             (fgets(buffer.data(), buffer.size(), pipe) != nullptr))
      {
         line_buffer.append(buffer.data());

         size_t pos = 0;
         while ((pos = line_buffer.find('\n')) != std::string::npos)
         {
            std::string_view line(line_buffer.data(), pos);

            // if ending '\r' is found, remove it by reducing size
            if (!line.empty() && line.back() == '\r')
            {
               line.remove_suffix(1);
            }

            // 3. Invia la view al consumer
            m_parser->parse_line( line);

            // Rimuove la riga processata dal buffer principale
            line_buffer.erase(0, pos + 1);
        }
      }

      _pclose(pipe);

      return PIPE_OK;
   }

   const std::list<std::unique_ptr<struct Process>>& MevPipe::processes() const
   {
      return m_parser->processes();
   }

   const std::vector<struct EventSample>& MevPipe::events() const
   {
      return m_parser->events();
   }

   const std::list<std::string>& MevPipe::issues() const
   {
      return m_parser->issues();
   }

} // namespace IntegrityLog

