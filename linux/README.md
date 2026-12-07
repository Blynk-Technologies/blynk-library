# Linux Quick Start Guide (Ubuntu, Raspberry Pi, ...)

0. Connect your Raspberry Pi to the internet and open its console. ^_^

1. On Raspberry Pi, install WiringPi:
    https://github.com/WiringPi/WiringPi

2. Download Blynk:
    ```bash
    $ git clone https://github.com/Blynk-Technologies/blynk-library.git
    $ cd blynk-library/linux
    ```

3. Open `main.cpp` and fill in the `BLYNK_TEMPLATE_ID` and `BLYNK_TEMPLATE_NAME` of your Blynk Template
   (the build fails until these are set). Alternatively, pass them in the environment:
    ```bash
    $ export CXXFLAGS='-DBLYNK_TEMPLATE_ID="\"TMPLxxxxxx\"" -DBLYNK_TEMPLATE_NAME="\"Device\""'
    ```

4. Install OpenSSL headers, and build Blynk:
    ```bash
    $ sudo apt-get install libssl-dev
    $ make clean all target=raspberry   # on Raspberry Pi
    $ make clean all                    # on other Linux systems
    ```

5. Run Blynk:
    ```bash
    $ sudo ./blynk --token=YourAuthToken
    ```

We have also provided a build script, you can try just running (inside of the "linux" directory):

```bash
$ ./build.sh raspberry
```

## Secure connection

By default, Blynk connects over TLS (port 443), preferring TLS 1.3.
The server certificate is checked against the root CAs built into the library.
On reconnect, the session is resumed with a session ticket, which makes the handshake shorter.

To trust other CAs (i.e. for your own server), pass a PEM file:

```bash
$ ./blynk --token=YourAuthToken --server=my.server.com --cafile=/path/to/ca.pem
```

To connect over plain TCP (port 80) instead, build with `ssl=0`:

```bash
$ make clean all ssl=0
```

**Note:** without TLS, the auth token and all data are sent unencrypted.
