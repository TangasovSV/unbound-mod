#!/bin/sh
set -e

UB_SRC=$(find /usr/ports/dns/unbound/work -maxdepth 1 -type d -name "unbound-*" | head -n 1)
mkdir -p /usr/local/etc/unbound

cc -O2 -Wall -Wextra -fPIC -c \
    -I"${UB_SRC}" \
    -I/usr/local/include \
    /root/ub_mod/ub_bridge.c \
    -o /root/ub_mod/ub_bridge.o

clang++ -std=c++17 -O2 -Wall -Wextra -fPIC -c \
    /root/ub_mod/logger_mod.cpp \
    -o /root/ub_mod/logger_mod.o



cc -shared \
    /root/ub_mod/ub_bridge.o \
    /root/ub_mod/logger_mod.o \
    -Wl,-Bstatic -lc++ -lcxxrt -lm -Wl,-Bdynamic -lpthread \
    -o /usr/local/etc/unbound/lib/logger_mod.so


#cc -shared \
#    /root/ub_mod/ub_bridge.o \
#    /root/ub_mod/logger_mod.o \
#    -Wl,-Bstatic -lc++ -lcxxrt -Wl,-Bdynamic -lm -lpthread \
#    -o /usr/local/etc/unbound/lib/logger_mod.so

#clang++ -shared -static-libstdc++ \
#    /root/ub_mod/ub_bridge.o \
#    /root/ub_mod/logger_mod.o \
#    -o /usr/local/etc/unbound/logger_mod.so

echo "OK: /usr/local/etc/unbound/logger_mod.so собран!"




