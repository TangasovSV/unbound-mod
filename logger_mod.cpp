#include <cstdio>

static std::FILE* log_fp = nullptr;

extern "C" {

int cpp_init(void) {
    log_fp = std::fopen("/tmp/unbound_resolved.log", "a");
    return log_fp ? 1 : 0;
}

void cpp_deinit(void) {
    if (log_fp) {
        std::fclose(log_fp);
        log_fp = nullptr;
    }
}

void cpp_on_resolved(const char* qname, const char* ip) {
    if (!log_fp || !qname || !ip) return;
    std::fprintf(log_fp, "QUERY: %s -> IP: %s\n", qname, ip);
    std::fflush(log_fp);
}

}
