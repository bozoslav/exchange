//
// Minimal order-receiving server. Accepts one client at a time on :12345,
// reads OUCH EnterOrder messages in a loop and prints each one.
//

#include "protocol.hpp"

#include <boost/asio.hpp>
#include <iostream>
#include <stdexcept>
#include <string>

using boost::asio::ip::tcp;

int main() {
    try {
        boost::asio::io_context io;
        tcp::acceptor acceptor(io, tcp::endpoint(tcp::v4(), 12345));
        std::cout << "[server] listening on 12345\n";

        for (;;) {
            tcp::socket sock(io);
            acceptor.accept(sock);
            std::cout << "[server] client " << sock.remote_endpoint() << " connected\n";

            try {
                for (;;) {
                    ouch::EnterOrder o{};
                    boost::asio::read(sock, boost::asio::buffer(&o, sizeof(o)));
                    ouch::decode(o);
                    if (o.msg_type != ouch::EnterOrder::TYPE) {
                        throw std::runtime_error("unexpected message type");
                    }

                    std::cout << "[server] recv "
                              << (o.side == ouch::Side::Buy ? "BUY  " : "SELL ")
                              << o.shares << " "
                              << std::string(o.stock, sizeof(o.stock))
                              << " @ " << (o.price / 10000.0) << "\n";
                }
            } catch (std::exception& e) {
                std::cout << "[server] client disconnected: " << e.what() << "\n";
            }
        }
    } catch (std::exception& e) {
        std::cerr << "[server] fatal: " << e.what() << "\n";
        return 1;
    }
}
