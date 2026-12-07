#!/bin/bash

case "$1" in
raspberry)
    sudo apt-get update
    sudo apt-get install build-essential git libssl-dev
    if [ ! -d wiringPi ]; then
        git clone https://github.com/WiringPi/WiringPi.git wiringPi
    fi
    cd wiringPi
    git pull origin
    ./build
    gpio -v
    cd ..
    make clean all target=raspberry
    exit 0
    ;;
linux)
    make clean all
    exit 0
    ;;
esac

echo "Please specify platform: raspberry, linux"
exit 1
