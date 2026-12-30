#!/bin/sh

cd "$(dirname "$(realpath -- "$0")")";
cd ../../../tests

export TKSDL_VIEWPOS="-800;300"
tks test_5_client &
