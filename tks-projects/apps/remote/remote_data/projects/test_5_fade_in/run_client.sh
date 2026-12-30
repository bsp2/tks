#!/bin/sh

cd "$(dirname "$(realpath -- "$0")")";
cd ../../../tests

export TKSDL_VIEWPOS="100;300"
tks test_5_client &
