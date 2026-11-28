APP_NAME    := cxx_hello
SRCS        := cxx_hello.cpp
RAW_SURFACE := 1
# A C++ app needs its constructor table in the image. Without this flag
# mkrelocapp drops .init_array and the constructor silently never runs.
# Build with `make MKRELOC_FLAGS=` to see that failure on screen.
MKRELOC_FLAGS ?= --all-alloc
include ../../sdk/hb_app.mk
