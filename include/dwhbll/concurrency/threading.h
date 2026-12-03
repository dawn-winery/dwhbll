#pragma once

#ifndef _WIN32

namespace dwhbll::concurrency {
    void pin_thread_to_core(int core);
}

#endif // _WIN32
