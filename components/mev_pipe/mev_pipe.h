#ifndef MEV_PIPE_H
#define MEV_PIPE_H

#include <string>
#include <vector>
#include <list>
#include <memory>

#include <parser_types.h>


namespace IntegrityLog
{

class Parser;

enum PipeResult
{
   PIPE_OK = 0,
   PIPE_FAILURE,
   PIPE_GDUMP_NOT_FOUND
};

class MevPipe
{
public:
   MevPipe( const std::string& mev_path);

   PipeResult convert( void);

   const std::list<std::unique_ptr<struct Process>>& processes() const;

   const std::vector<struct EventSample>& events() const;

   const std::list<std::string>& issues() const;

private:
   std::string m_mev_path;
   std::unique_ptr<Parser> m_parser;
};

} // namespace IntegrityLog
#endif // MEV_PIPE_H

