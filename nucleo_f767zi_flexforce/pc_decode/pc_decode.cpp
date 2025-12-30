#include <fcntl.h>
#include <unistd.h>
#include <termios.h>
#include <cstring>
#include <iostream>
#include <vector>
#include <chrono>
#include <cstdint>

/* ===================== Protocol ===================== */

constexpr uint16_t HEADER = 0xA5A5;
constexpr size_t   N_CHANNELS = 7;

#pragma pack(push, 1)
struct AdcRaw
{
    uint16_t header;
    uint16_t adc_raw[N_CHANNELS];
};
#pragma pack(pop)

static_assert(sizeof(AdcRaw) == 16, "Frame size mismatch");


/* ===================== Serial ===================== */

int open_serial(const char* device)
{
    int fd = open(device, O_RDWR | O_NOCTTY | O_SYNC);
    if (fd < 0)
    {
        perror("open");
        return -1;
    }

    termios tty{};
    if (tcgetattr(fd, &tty) != 0)
    {
        perror("tcgetattr");
        close(fd);
        return -1;
    }

    cfsetospeed(&tty, B115200);
    cfsetispeed(&tty, B115200);

    tty.c_cflag = (tty.c_cflag & ~CSIZE) | CS8;
    tty.c_cflag |= CREAD | CLOCAL;
    tty.c_cflag &= ~(PARENB | PARODD);
    tty.c_cflag &= ~CSTOPB;
    tty.c_cflag &= ~CRTSCTS;

    tty.c_lflag = 0;
    tty.c_iflag = 0;
    tty.c_oflag = 0;

    tty.c_cc[VMIN]  = 1;
    tty.c_cc[VTIME] = 1;

    tcsetattr(fd, TCSANOW, &tty);
    return fd;
}

/* ===================== Main ===================== */

int main()
{
    const char* port = "/dev/ttyACM1";
    int fd = open_serial(port);
    if (fd < 0)
        return -1;

    std::vector<uint8_t> rx;
    rx.reserve(2048);

    uint32_t msg_count = 0;
    auto last_time = std::chrono::steady_clock::now();

    while (true)
    {
        uint8_t buf[64];
        int n = read(fd, buf, sizeof(buf));
        if (n > 0)
        {
            rx.insert(rx.end(), buf, buf + n);
        }

        /* -------- Frame parser -------- */
        while (rx.size() >= 2)
        {
            uint16_t hdr = rx[0] | (rx[1] << 8);

            if (hdr != HEADER)
            {
                rx.erase(rx.begin());   // resync
                continue;
            }

            if (rx.size() < sizeof(AdcRaw))
                break;

            AdcRaw frame;
            std::memcpy(&frame, rx.data(), sizeof(frame));
            rx.erase(rx.begin(), rx.begin() + sizeof(frame));

            msg_count++;

            // Example debug
            // std::cout << frame.adc_raw[0] << std::endl;
        }

        /* -------- 1 second counter -------- */
        auto now = std::chrono::steady_clock::now();
        if (std::chrono::duration_cast<std::chrono::milliseconds>(now - last_time).count() >= 1000)
        {
            std::cout << "Messages per second: " << msg_count << std::endl;
            msg_count = 0;
            last_time = now;
        }
    }

    close(fd);
    return 0;
}
