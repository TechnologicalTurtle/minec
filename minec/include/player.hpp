#include "include/net/connection.hpp"

namespace minec
{

    class player
    {
    private:
        connection connection_;
    public:
        player(std::string address);
    };
}