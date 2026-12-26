// CowKit (c) 2026 Forrest Cowcat. MIT, see LICENSE.
#include <atomic>
#include <cerrno>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <random>
#include <thread>
#include <string>
#include <pthread.h>
#include <pwd.h>
#include <unistd.h>
#include <cowkit_posix_prelude.h>
extern "C" int cowkit_test_records();
extern "C" int cowkit_test_wait_ended(pthread_t);
#define CHECK(expr) do { if (!(expr)) { std::fprintf(stderr,"FAIL line %d: %s\n",__LINE__,#expr); std::abort(); } } while(false)
namespace {
std::atomic<bool> gate{false};
std::atomic<int> cleaned{0};
int marker=42;
void clean(void*) { ++cleaned; }
void* quick(void* value) { return value; }
void* blocked(void* value) {
    while (!gate.load()) std::this_thread::yield();
    return value;
}
void* explicitExit(void* value) {
    pthread_cleanup_push(clean,nullptr);
    pthread_exit(value);
    pthread_cleanup_pop(0);
    return nullptr;
}
void drain() {
    for (int i=0;i<10000 && cowkit_test_records();++i)
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    CHECK(cowkit_test_records()==0);
}
void* draws(void* value) {
    for(int i=0;i<10000;++i) {
        if (value && i%251==0) srand48(i);
        const auto a=drand48();
        const auto b=lrand48();
        CHECK(a>=0 && a<1 && b>=0);
    }
    return value;
}
}
int main() {
    pthread_t t{};
    void* result=nullptr;
    CHECK(pthread_create(&t,nullptr,blocked,nullptr)==0);
    CHECK(pthread_detach(t)==0);
    CHECK(pthread_detach(t)==EINVAL && pthread_join(t,nullptr)==EINVAL);
    gate=true; drain();
    CHECK(pthread_create(&t,nullptr,quick,nullptr)==0);
    CHECK(cowkit_test_wait_ended(t) && cowkit_test_records()==1);
    CHECK(pthread_detach(t)==0); drain();
    CHECK(pthread_create(&t,nullptr,quick,&marker)==0);
    CHECK(pthread_join(t,&result)==0 && result==&marker);
    result=nullptr;
    CHECK(pthread_create(&t,nullptr,explicitExit,&marker)==0);
    CHECK(pthread_join(t,&result)==0 && result==&marker && cleaned.load()==1);
    pthread_attr_t attr{};
    CHECK(pthread_attr_init(&attr)==0);
    CHECK(pthread_attr_setdetachstate(&attr,42)==EINVAL);
    CHECK(pthread_attr_setdetachstate(&attr,PTHREAD_CREATE_DETACHED)==0);
    CHECK(pthread_create(&t,&attr,explicitExit,nullptr)==0);
    drain(); CHECK(cleaned.load()==2);
    for(int i=0;i<1024;++i) {
        CHECK(pthread_create(&t,i%2 ? &attr : nullptr,quick,nullptr)==0);
        if (i%2==0) CHECK(pthread_detach(t)==0);
        if (i%32==31) drain();
    }
    CHECK(pthread_attr_destroy(&attr)==0);
    drain();
    std::puts("detach / exit / join / 1024 workers PASS (0 live records)");
    std::mt19937 baseline(12345u);
    srand48(12345);
    for (int i=0;i<1000;++i) {
        CHECK(drand48()==std::uniform_real_distribution<double>(0.0,1.0)(baseline));
        CHECK(lrand48()==static_cast<long>(baseline()>>1));
    }
    pthread_t workers[8]{};
    for (auto& worker:workers) CHECK(pthread_create(&worker,nullptr,draws,&marker)==0);
    for (auto worker:workers) CHECK(pthread_join(worker,nullptr)==0);
    drain();
    std::puts("seeded sequence + concurrent RNG PASS");
    CHECK(getuid()==1000 && geteuid()==getuid() && !getpwuid(0));
    const auto* p=getpwuid(getuid());
    CHECK(p && p->pw_uid==getuid() && p->pw_name && p->pw_dir);
    const std::string name=p->pw_name, home=p->pw_dir;
    p=getpwnam(name.c_str());
    CHECK(p && p->pw_uid==geteuid() && home==p->pw_dir && name==p->pw_name);
    std::puts("UID / passwd / home round trip PASS");
}
