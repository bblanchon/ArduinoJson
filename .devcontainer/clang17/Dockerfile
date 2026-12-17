FROM ubuntu:24.04

RUN apt-get update
RUN apt-get install -y cmake git clang-17 libc++-17-dev libc++abi-17-dev

RUN for f in /usr/lib/llvm-17/bin/*; do \
    update-alternatives --install /usr/bin/$(basename $f) $(basename $f) $f 100; \
    done

ENV CC=clang CXX=clang++
