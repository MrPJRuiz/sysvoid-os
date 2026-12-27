// Local CPU throughput and wake latency. No network, disk writes or elevated scheduling.
#include <algorithm>
#include <chrono>
#include <thread>
#include <vector>
#include <iostream>
#include <fstream>
#include <sys/utsname.h>
#include <unistd.h>
#include <cstdint>

int main(int argc,char **argv) {
    using namespace std::chrono;
    utsname os{};
    uname(&os);
    std::cout<<"sysVoid OS    •    "<<os.release<<"    •    "<<std::thread::hardware_concurrency()<<" logical CPUs\n";
    std::ifstream uptime("/proc/uptime");
    double seconds=0;uptime>>seconds;
    std::cout<<"Uptime "<<seconds<<" seconds\n";
    std::ifstream ram("/proc/meminfo");
    std::string line;
    while (getline(ram,line)) if (line.starts_with("MemAvailable:") || line.starts_with("SwapTotal:")) std::cout<<line<<"\n";
    std::cout<<"Measuring 1 ms timer wakeups for 5 seconds…"<<std::endl;
    std::vector<long> delay;
    auto next=steady_clock::now();
    for (int i=0;i<5000;i++) {
        next+=milliseconds(1);
        std::this_thread::sleep_until(next);
        auto now=steady_clock::now();
        delay.push_back(duration_cast<microseconds>(now-next).count());
        if(now>next+milliseconds(1)) next=now;
    }
    std::sort(delay.begin(),delay.end());
    std::cout<<"Wake delay in µs    p50 "<<delay[2499]<<"    p95 "<<delay[4749]<<"    p99 "<<delay[4949]<<"    max "<<delay.back()<<"\n";
    uint64_t x=43;
    auto start=steady_clock::now();
    for (long i=0;i<300000000;i++) {x^=x<<13;x^=x>>7;x^=x<<17;}
    auto elapsed=duration_cast<milliseconds>(steady_clock::now()-start).count();
    std::cout<<"Single-thread integer loop   "<<elapsed<<" ms    checksum "<<x<<"\nLower times are better. Results vary with load. This is not a game FPS test.\n";
    if (argc==1 && isatty(0)) {std::cout<<"Press Enter to close.";std::cin.get();}
}
