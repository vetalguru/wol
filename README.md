# wol

[![CI](https://github.com/vetalguru/wol/actions/workflows/ci.yml/badge.svg)](https://github.com/vetalguru/wol/actions/workflows/ci.yml)

Wake-on-LAN utility for Linux: wakes computers up over the network. No dependencies, no root needed.

```console
$ wol 00:1A:2B:3C:4D:5E
Sent a magic packet for 00:1a:2b:3c:4d:5e to 255.255.255.255:9
```

## Usage

```sh
wol 00:1A:2B:3C:4D:5E                         # broadcast to the local network
wol 00-1A-2B-3C-4D-5E 00:1A:2B:3C:4D:5F       # several computers, with : or - in the address
wol -i eth1 00:1A:2B:3C:4D:5E                 # through a chosen network interface
wol -a 192.168.1.255 -p 7 00:1A:2B:3C:4D:5E   # to the broadcast address of a subnet, another port
wol -s DE:AD:BE:EF:00:01 00:1A:2B:3C:4D:5E    # with a SecureOn password
```

| Option | Meaning | Default |
| --- | --- | --- |
| `-a`, `--address` | IPv4 address to send to | `255.255.255.255` |
| `-p`, `--port` | UDP port | `9` |
| `-i`, `--interface` | network interface to send through | the system chooses one |
| `-s`, `--secureon` | SecureOn password, 6 bytes written like a MAC address | none |
| `-h`, `--help` | show the help | |
| `-V`, `--version` | show the version | |

| Exit code | Meaning |
| --- | --- |
| 0 | all packets are sent |
| 1 | something is not sent, the reason is on the standard error |
| 2 | wrong usage, nothing is sent |

Exit code 0 does not mean that the computer woke up: Wake-on-LAN has no answer.

## If the computer does not wake up

- **Several networks** (Wi-Fi and cable, VPN, Docker): a broadcast leaves through one interface only, usually that of the
  default route. Choose the right one with `-i`, or give the broadcast address of its subnet with `-a`.
- **The address**: a computer that sleeps does not answer to its own IP address, so send to a broadcast address.
- **WSL 2** in its default NAT mode is a network of its own, and a broadcast from it does not reach the home network. Run
  `wol` on a computer that is connected directly.
- **The target**: Wake-on-LAN has to be on in its BIOS and in its system (`ethtool eth0` on Linux must show
  `Wake-on: g`).
- `-i` without root needs Linux 5.7 or later.

The SecureOn password travels unencrypted, and other users of the computer can see it in the list of processes. It is not
a secret in the usual sense.

## Build

Needs CMake 3.14 and a compiler with C++17.

```sh
cmake -S . -B build
cmake --build build
sudo cmake --install build
```

## Development

```sh
cmake -S . -B build -DWOL_BUILD_TESTS=ON    # needs GoogleTest and Python 3.10
cmake --build build
sudo ctest --test-dir build --output-on-failure
tools/lint.sh build                         # configure with -DCMAKE_CXX_COMPILER=clang++ for this
```

The network test makes two interfaces in a network namespace of its own and compares every byte that leaves them. It
needs root and is skipped without it. No packet leaves the computer.

## License

[MIT](LICENSE)
