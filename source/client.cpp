#include "protocol.hpp"

#include <algorithm>
#include <boost/asio.hpp>
#include <cstring>
#include <iostream>
#include <sstream>
#include <string>
#include <string_view>

using boost::asio::ip::tcp;

namespace {

template <std::size_t N>
void fill_padded(char (&field)[N], std::string_view value) {
    std::memset(field, ' ', N);
    std::memcpy(field, value.data(), std::min(N, value.size()));
}

} // namespace

int main(int argc, char* argv[]) {
    try {
        const char* host = (argc > 1) ? argv[1] : "127.0.0.1";
        const char* port = (argc > 2) ? argv[2] : "12345";
        uint64_t sequence = 1;

        boost::asio::io_context io;
        tcp::resolver resolver(io);
        tcp::socket sock(io);
        boost::asio::connect(sock, resolver.resolve(host, port));
        std::cout << "[client] connected to " << sock.remote_endpoint() << "\n";

        std::string line;
        while (std::getline(std::cin, line)) {
            std::istringstream is(line);
            std::string cmd, sym;
            uint32_t qty;
            double px_d;
            if (!(is >> cmd >> qty >> sym >> px_d)) {
                std::cout << "  usage: BUY|SELL <qty> <symbol> <price>\n";
                continue;
            }

            ouch::EnterOrder o{};
            o.msg_type = ouch::EnterOrder::TYPE;
            fill_padded(o.order_token, "CLI" + std::to_string(sequence++));
            o.side = (cmd == "BUY" || cmd == "buy") ? ouch::Side::Buy : ouch::Side::Sell;
            o.shares = qty;
            fill_padded(o.stock, sym);
            o.price = static_cast<uint32_t>(px_d * 10000.0 + 0.5);
            o.time_in_force = ouch::tif::SYSTEM_HOURS;
            fill_padded(o.firm, "CLNT");
            o.display = ouch::Display::Anonymous;
            o.capacity = ouch::Capacity::Agency;
            o.intermarket_sweep_eligibility = ouch::ISE::NotEligible;
            o.minimum_quantity = 0;
            o.cross_type = ouch::CrossType::Continuous;
            o.customer_type = ouch::CustomerType::Default;

            ouch::encode(o);
            boost::asio::write(sock, boost::asio::buffer(&o, sizeof(o)));
            std::cout << "  -> sent " << cmd << " " << qty << " " << sym << " @ " << px_d << "\n";
        }
    } catch (std::exception& e) {
        std::cerr << "[client] fatal: " << e.what() << "\n";
        return 1;
    }
}
