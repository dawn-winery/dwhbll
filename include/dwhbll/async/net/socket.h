#pragma once

#ifndef _WIN32

#include <memory>
#include <dwhbll/async/net/isocket.h>
#include <dwhbll/concurrency/coroutine/task.h>
#include <dwhbll/network/address.h>
#include <dwhbll/stl_ext/result.h>

namespace dwhbll::async::net {
    class socket : public isocket {
        int fd{-1};
        network::address addr{};

        bool shutdown {false};
        bool nodelay_ {false};

        static concurrency::coroutine::task<stl_ext::Result<std::unique_ptr<socket>, int>> connect_internal(bool use_ipv6, const network::address &endpoint, int socktype);

    public:
        socket();

        explicit socket(int fd);

        socket(int fd, network::address addr);

        ~socket() override;

        socket(const socket &other) = delete;

        socket(socket &&other) noexcept;

        socket & operator=(const socket &other) = delete;

        socket & operator=(socket &&other) noexcept;

        [[nodiscard]] bool is_shutdown() const noexcept override;
        [[nodiscard]] bool has_socket() const noexcept override;

        void set_nodelay(bool state) noexcept override;
        [[nodiscard]] bool get_nodelay() const noexcept override;

        void close() noexcept override;

        [[nodiscard]] const network::address& get_address() const noexcept override;

        /**
         * @brief Connect TCP Socket
         * @param use_ipv6 Whether to use IPv6, if the endpoint is specified as v4 ip it doesn't matter, if DNS resolves to only v4 it also doesn't matter
         * @param endpoint Address to connect to, or domain, domain will be resolved
         * @return Socket if connected
         */
        [[nodiscard]] static concurrency::coroutine::task<stl_ext::Result<std::unique_ptr<socket>, int>> connect_tcp(bool use_ipv6, const network::address &endpoint);

        /**
         * @brief Connect UDP Socket
         * @param use_ipv6 Whether to use IPv6, if the endpoint is specified as v4 ip it doesn't matter, if DNS resolves to only v4 it also doesn't matter
         * @param endpoint Address to connect to, or domain, domain will be resolved
         * @return Socket if connected
         */
        [[nodiscard]] static concurrency::coroutine::task<stl_ext::Result<std::unique_ptr<socket>, int>> connect_udp(bool use_ipv6, const network::address &endpoint);

        [[nodiscard]] concurrency::coroutine::task<stl_ext::Result<stl_ext::UNIT, int>> read(std::span<std::uint8_t> buffer) override;

        [[nodiscard]] concurrency::coroutine::task<stl_ext::Result<stl_ext::UNIT, int>> write(std::span<const std::uint8_t> buffer) override;

        [[nodiscard]] concurrency::coroutine::task<stl_ext::Result<ssize_t, int>> read_some(std::span<std::uint8_t> buffer) override;

        [[nodiscard]] concurrency::coroutine::task<stl_ext::Result<ssize_t, int>> write_some(std::span<const std::uint8_t> buffer) override;

        [[nodiscard]] concurrency::coroutine::task<stl_ext::Result<stl_ext::UNIT, int>> flush() override;
    };
}

#endif // _WIN32
