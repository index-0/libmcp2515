cmake_minimum_required(VERSION 3.16)

idf_component_register(
  SRCS
    src/api.c
    src/spi.c

  INCLUDE_DIRS
    include

  REQUIRES
    driver

  PRIV_REQUIRES
    freertos
)
