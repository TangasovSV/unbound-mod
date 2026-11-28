#!/bin/sh
set -e

UB_SRC=$(find /usr/ports/dns/unbound/work -maxdepth 1 -type d -name "unbound-*" | head -n 1)
proj="/usr/local/etc/unbound"
#mkdir -p /usr/local/etc/unbound

cc -O2 -Wall -Wextra -fPIC -c \
    -I"${UB_SRC}" \
    -I/usr/local/include \
    ${proj}/ub_mod/ub_bridge.c \
    -o ${proj}/ub_mod/ub_bridge.o

clang++ -std=c++17 -O2 -Wall -Wextra -fPIC -c \
    ${proj}/ub_mod/logger_mod.cpp \
    -o ${proj}/ub_mod/logger_mod.o
#clang++ -std=c++17 -O2 -Wall -Wextra -fPIC -fno-exceptions -fno-rtti -c \
#    ${proj}/ub_mod/logger_mod.cpp \
#    -o ${proj}/ub_mod/logger_mod.o



cc -shared \
    ${proj}/ub_mod/ub_bridge.o \
    ${proj}/ub_mod/logger_mod.o \
    -o /usr/local/etc/unbound/lib/logger_mod.so

#cc -shared \
#    ${proj}/ub_mod/ub_bridge.o \
#    ${proj}/ub_mod/logger_mod.o \
#    -Wl,-Bstatic -lc++ -lcxxrt -lm -Wl,-Bdynamic -lpthread \
#    -o /usr/local/etc/unbound/lib/logger_mod.so


#clang++ -shared -static-libstdc++ \
#    /root/ub_mod/ub_bridge.o \
#    /root/ub_mod/logger_mod.o \
#    -o /usr/local/etc/unbound/logger_mod.so

echo "OK: /usr/local/etc/unbound/logger_mod.so собран!"




