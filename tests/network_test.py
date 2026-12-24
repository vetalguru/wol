"""Runs wol in a network of its own with two interfaces and looks at the frames that leave each of them.

Usage: network_test.py PATH_TO_WOL

Needs Linux, root and iproute2. The network lives in a separate namespace, so nothing leaves the computer.
"""

import os
import socket
import subprocess
import sys

SKIPPED = 77
MAC = "00:1A:2B:3C:4D:5E"
MAGIC = b"\xff" * 6 + bytes.fromhex(MAC.replace(":", "")) * 16
ETH_P_IP = 0x0800
UDP = 17


def ip(arguments: str) -> None:
    subprocess.run(["ip", *arguments.split()], check=True)


def make_network() -> None:
    for number in (1, 2):
        ip(f"link add wol{number} type veth peer name peer{number}")
        ip(f"address add 10.0.{number}.1/24 dev wol{number}")
        ip(f"link set wol{number} up")
        ip(f"link set peer{number} up")
    ip("route add default via 10.0.1.254")


def listen(interface: str) -> socket.socket:
    listener = socket.socket(socket.AF_PACKET, socket.SOCK_RAW, socket.htons(ETH_P_IP))
    listener.bind((interface, ETH_P_IP))
    return listener


def received(listener: socket.socket, wait: float) -> list[tuple[str, str, str, int, bytes]]:
    """Link address, source, destination, port and content of every UDP packet.

    Waits for the first one as long as told, and for more only a moment.
    """
    packets = []
    while True:
        listener.settimeout(0.1 if packets else wait)
        try:
            frame = listener.recv(2048)
        except TimeoutError:
            return packets
        header = 14 + (frame[14] & 0x0F) * 4
        if frame[14 + 9] != UDP:
            continue
        port, length = (int.from_bytes(frame[header + at : header + at + 2], "big") for at in (2, 4))
        packets.append(
            (
                frame[:6].hex(":"),
                socket.inet_ntoa(frame[26:30]),
                socket.inet_ntoa(frame[30:34]),
                port,
                frame[header + 8 : header + length],
            )
        )


def main() -> int:
    if os.geteuid() != 0:
        print("skipped: needs root")
        return SKIPPED
    program = os.path.abspath(sys.argv[1])
    if "WOL_TEST_NAMESPACE" not in os.environ:
        environment = {**os.environ, "WOL_TEST_NAMESPACE": "1"}
        command = ["unshare", "--net", sys.executable, __file__, program]
        return subprocess.run(command, env=environment, check=False).returncode

    no_network = subprocess.run([program, MAC], capture_output=True, text=True, check=False)
    assert no_network.returncode == 1, no_network
    assert no_network.stderr == "wol: cannot send the packet: Network is unreachable\n", no_network

    make_network()
    peers = [listen("peer1"), listen("peer2")]

    def check(arguments: list[str], interface: int, address: str, port: int = 9, content: bytes = MAGIC) -> None:
        subprocess.run([program, *arguments, MAC], check=True)
        frame = ("ff:ff:ff:ff:ff:ff", f"10.0.{interface}.1", address, port, content)
        right, other = received(peers[interface - 1], wait=5), received(peers[2 - interface], wait=0.1)
        assert (right, other) == ([frame], []), f"{arguments}: {right}, {other}"

    # Without options the packet follows the default route, as it did in version 1.0.
    check([], 1, "255.255.255.255")
    check(["-i", "wol1"], 1, "255.255.255.255")
    check(["-i", "wol2"], 2, "255.255.255.255")
    check(["-a", "10.0.2.255", "-p", "7"], 2, "10.0.2.255", port=7)
    password = bytes.fromhex("deadbeef0001")
    check(["-i", "wol2", "-s", password.hex(":")], 2, "255.255.255.255", content=MAGIC + password)
    print("all packets are right")
    return 0


if __name__ == "__main__":
    sys.exit(main())
