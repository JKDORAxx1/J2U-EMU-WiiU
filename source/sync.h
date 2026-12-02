// Envoltorio mínimo de hilo + mutex: SDL en Wii U (seguro con la toolchain wut), std::thread en PC.
#pragma once
#ifdef __WIIU__
#include <SDL2/SDL.h>
struct Mtx {
    SDL_mutex *m;
    Mtx() : m(SDL_CreateMutex()) {}
    ~Mtx() { SDL_DestroyMutex(m); }
    Mtx(const Mtx &) = delete; Mtx &operator=(const Mtx &) = delete;
    void lock() { SDL_LockMutex(m); }
    void unlock() { SDL_UnlockMutex(m); }
    bool tryLock() { return SDL_TryLockMutex(m) == 0; }
};
struct Thr {
    SDL_Thread *t = nullptr;
    bool start(int (*fn)(void *), void *arg, unsigned stackBytes = 2u << 20, const char *name = "J2ME-VM") {
#if SDL_VERSION_ATLEAST(2, 0, 9)
        t = SDL_CreateThreadWithStackSize(fn, name, stackBytes, arg);
#else
        (void)stackBytes;
        t = SDL_CreateThread(fn, name, arg);
#endif
        return t != nullptr;
    }
    bool joinable() const { return t != nullptr; }
    void join() { if (t) { SDL_WaitThread(t, nullptr); t = nullptr; } }
};
inline void sleepMs(int ms) { SDL_Delay((Uint32)ms); }
inline void yieldNow() { SDL_Delay(0); }
#else
#include <chrono>
#include <mutex>
#include <thread>
struct Mtx {
    std::mutex m;
    void lock() { m.lock(); }
    void unlock() { m.unlock(); }
    bool tryLock() { return m.try_lock(); }
};
struct Thr {
    std::thread t;
    bool start(int (*fn)(void *), void *arg, unsigned = 0, const char * = nullptr) { t = std::thread([fn, arg] { fn(arg); }); return true; }
    bool joinable() const { return t.joinable(); }
    void join() { if (t.joinable()) t.join(); }
};
inline void sleepMs(int ms) { std::this_thread::sleep_for(std::chrono::milliseconds(ms)); }
inline void yieldNow() { std::this_thread::yield(); }
#endif
