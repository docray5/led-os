WIP

simple project to play around with an 8x8 pixel board (so that it's more than just decoration)

## running on the pi

first download the header for the board (run any directory)
```bash
sudo apt update && sudo apt install -y build-essential cmake git
git clone https://github.com/jgarff/rpi_ws281x.git
cmake -S rpi_ws281x -B rpi_ws281x/build -DBUILD_SHARED=OFF -DBUILD_TEST=OFF
cmake --build rpi_ws281x/build -j
sudo cmake --install rpi_ws281x/build
```

then clone this repo and build:
```bash
git clone
cd 
cmake -B build -DENABLE_WS2812=ON
cmake --build build -j
sudo ./build/main --ws2812 --no-serpentine --flip-y --flip-x --brightness 100
```

command to check if the LED board is too heavy for the pi's psu
```bash
vcgencmd get_throttled
```
if everything is healthy it should return: `throttled=0x0`
