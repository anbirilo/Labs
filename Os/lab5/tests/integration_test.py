#!/usr/bin/env python3
"""End-to-end tests for laboratory work No. 5.

The tests build a staging directory where:
  * Server.exe is the real server;
  * Client.exe is a test launcher (client_launcher.exe);
  * RealClient.exe is the real client.

Thus the real server starts real client processes, and every client receives a
scripted console input. The launcher writes timestamped logs, which lets the
test verify the required concurrency semantics.
"""

from __future__ import annotations

import argparse
import os
import shutil
import socket
import struct
import subprocess
import sys
import time
from pathlib import Path

EMPLOYEE = struct.Struct("<i10s2xd")


def read_employees(path: Path) -> list[tuple[int, str, float]]:
    data = path.read_bytes()
    assert len(data) % EMPLOYEE.size == 0, f"bad file size: {len(data)}"
    result = []
    for offset in range(0, len(data), EMPLOYEE.size):
        number, name, hours = EMPLOYEE.unpack_from(data, offset)
        result.append((number, name.split(b"\0", 1)[0].decode("ascii"), hours))
    return result


def parse_log(path: Path) -> list[tuple[int, str]]:
    events = []
    for raw in path.read_text(encoding="utf-8", errors="replace").splitlines():
        if not raw.strip():
            continue
        stamp, _, text = raw.partition(" ")
        try:
            events.append((int(stamp), text))
        except ValueError:
            continue
    return events


def event_time(events, predicate, start=0):
    for index in range(start, len(events)):
        if predicate(events[index][1]):
            return events[index][0]
    return None


def text_of(events):
    return "".join(text for _, text in events)


def wait_until_ready(log_dir: Path, expected: int, timeout: float = 30.0):
    deadline = time.time() + timeout
    while time.time() < deadline:
        logs = list(log_dir.glob("*.log"))
        ready = 0
        for log in logs:
            try:
                if "READY" in log.read_text(encoding="utf-8", errors="replace"):
                    ready += 1
            except OSError:
                pass
        if ready >= expected:
            return
        time.sleep(0.05)
    raise AssertionError(f"only {ready}/{expected} clients became ready")


def run_case(build: Path, name: str, employees, scenarios, server_input,
             expected_clients: int):
    case = build / f"test_{name}"
    if case.exists():
        shutil.rmtree(case)
    scenario_dir = case / "scenarios"
    log_dir = case / "logs"
    scenario_dir.mkdir(parents=True)
    log_dir.mkdir(parents=True)

    shutil.copy2(build / "bin" / "Server.exe", case / "Server.exe")
    shutil.copy2(build / "client_launcher.exe", case / "Client.exe")
    shutil.copy2(build / "bin" / "Client.exe", case / "RealClient.exe")

    for file_name, content in scenarios.items():
        (scenario_dir / file_name).write_text(content, encoding="ascii")

    (case / "server_input.txt").write_text(server_input, encoding="ascii")

    environment = os.environ.copy()
    environment["LAB5_SCENARIO_DIR"] = str(scenario_dir)
    environment["LAB5_LOG_DIR"] = str(log_dir)
    environment["LAB5_START_FILE"] = str(case / "start.flag")

    with open(case / "server_input.txt", "r", encoding="ascii") as input_file, \
            open(case / "server_stdout.txt", "w", encoding="utf-8") as output_file:
        process = subprocess.Popen(
            [str(case / "Server.exe")],
            cwd=case,
            stdin=input_file,
            stdout=output_file,
            stderr=subprocess.STDOUT,
            env=environment,
        )

        try:
            wait_until_ready(log_dir, expected_clients)
            (case / "start.flag").write_text("go", encoding="ascii")
            process.wait(timeout=90)
        except BaseException:
            process.kill()
            process.wait(timeout=10)
            raise

    server_output = (case / "server_stdout.txt").read_text(
        encoding="utf-8", errors="replace")
    logs = {path.stem: parse_log(path) for path in log_dir.glob("*.log")}
    return case, server_output, logs


def assert_true(condition, message):
    if not condition:
        raise AssertionError(message)


def check_common(server_output, logs, expected_clients, case):
    assert_true(server_output.count("Started Client process #") == expected_clients,
                "server did not start the requested number of clients")
    assert_true(len(logs) == expected_clients,
                f"expected {expected_clients} client logs, got {len(logs)}")
    assert_true("--- Created binary file" in server_output,
                "created file was not printed")
    assert_true("--- Modified binary file" in server_output,
                "modified file was not printed")
    assert_true("All Client processes have finished." in server_output,
                "server did not wait for all clients")
    assert_true("Server stopped." in server_output,
                "server did not stop after the console command")

    created_position = server_output.find("--- Created binary file")
    started_position = server_output.find("Started Client process #")
    all_finished_position = server_output.find("All Client processes have finished.")
    last_finished_position = server_output.rfind("finished.", 0,
                                                  all_finished_position)
    modified_position = server_output.find("--- Modified binary file")
    assert_true(created_position < started_position,
                "clients were started before the created file was printed")
    assert_true(last_finished_position < modified_position,
                "the modified file was printed before all clients finished")

    for name, events in logs.items():
        assert_true(events, f"{name}: empty log")
        assert_true(any("START" in text for _, text in events),
                    f"{name}: no START marker")
        assert_true(any("READY" in text for _, text in events),
                    f"{name}: no READY marker")
        assert_true(any("GO" in text for _, text in events),
                    f"{name}: no GO marker")
        assert_true(any("EXIT code=0" in text for _, text in events),
                    f"{name}: client exited abnormally")
        assert_true(any("END" in text for _, text in events),
                    f"{name}: no END marker")


def find_log(logs, fragment):
    for name, events in logs.items():
        if fragment in name:
            return events
    raise AssertionError(f"log with '{fragment}' not found: {list(logs)}")


def check_concurrency(case, server_output, logs):
    check_common(server_output, logs, 6, case)

    s1 = find_log(logs, "reader_hold")
    s2 = find_log(logs, "reader_join")
    s3 = find_log(logs, "writer_one")
    s4 = find_log(logs, "reader_blocked")
    s5 = find_log(logs, "writer_two")
    s6 = find_log(logs, "record_two")

    # Reader 2 must receive the record while reader 1 still holds a shared
    # lock. Its own release command is sent 300 ms after the request.
    s1_release = event_time(s1, lambda t: "MARK release" in t)
    s2_response = event_time(s2, lambda t: "Record received from the server" in t)
    s2_release = event_time(s2, lambda t: "MARK release" in t)
    assert_true(s1_release is not None and s2_response is not None,
                "reader logs are incomplete")
    assert_true(s2_response < s1_release,
                "a second reader was blocked by an active reader")
    assert_true(s2_response < s2_release,
                "reader received the record only after its own release command")

    # A writer must wait for all active readers.
    s3_response = event_time(s3, lambda t: "Record received from the server" in t)
    assert_true(s3_response is not None, "writer did not receive the record")
    assert_true(s3_response >= s1_release - 100,
                "writer acquired the record before the readers released it")

    # A reader requested while a writer is active must wait for the writer.
    s3_finish = event_time(s3, lambda t: "MARK finish" in t)
    s4_response = event_time(s4, lambda t: "Record received from the server" in t)
    assert_true(s4_response is not None and s3_finish is not None,
                "writer/reader blocking logs are incomplete")
    assert_true(s4_response >= s3_finish - 100,
                "a reader was not blocked by an active writer")

    # A second writer must wait for the first writer and must see its commit.
    s5_response = event_time(s5, lambda t: "Record received from the server" in t)
    assert_true(s5_response is not None, "second writer did not receive the record")
    assert_true(s5_response >= s3_finish - 100,
                "second writer acquired the record before the first released it")
    s5_text = text_of(s5)
    assert_true("WriterOne" in s5_text and "200.00" in s5_text,
                "the second writer did not see the first writer's committed data")

    # Modifying another record must not be blocked by record 1.
    s6_response = event_time(s6, lambda t: "Record received from the server" in t)
    assert_true(s6_response is not None, "second-record writer got no response")
    assert_true(s6_response < s1_release - 300,
                "locking one record blocked access to another record")

    final = read_employees(case / "employees.bin")
    assert_true(final == [(1, "WriterTwo", 250.0), (2, "SecondRec", 77.0),
                          (3, "Sidorov", 90.0)],
                f"unexpected final file contents: {final}")
    assert_true("WriterTwo" in server_output and "SecondRec" in server_output,
                "server did not print the modified file")
    assert_true("Unknown command" in server_output,
                "server did not reject an unknown console command")

    created_section = server_output.split("--- Created binary file", 1)[1]
    created_section = created_section.split("Number of Client processes", 1)[0]
    assert_true("Ivanov" in created_section and "100.00" in created_section and
                "Petrov" in created_section and "120.00" in created_section,
                "the created file does not contain the console input data")


def check_single_client(case, server_output, logs):
    check_common(server_output, logs, 1, case)
    events = find_log(logs, "solo")
    text = text_of(events)

    assert_true("Server error: Record with this ID was not found." in text,
                "client did not report a missing record")
    assert_true(text.count("Record received from the server") >= 3,
                "client did not perform all requested operations")
    assert_true("The record was successfully updated." in text,
                "client did not commit the modified record")
    assert_true("Access to the record finished." in text,
                "client did not release access by a console command")
    assert_true("Solo" in text and "42.00" in text,
                "client did not read back the committed data")

    final = read_employees(case / "employees.bin")
    assert_true(final == [(1, "Solo", 42.0), (2, "Petrov", 120.0)],
                f"unexpected final file contents: {final}")


def free_tcp_port() -> int:
    with socket.socket(socket.AF_INET, socket.SOCK_STREAM) as probe:
        probe.bind(("127.0.0.1", 0))
        return probe.getsockname()[1]


def check_tcp_network(build: Path, host: str = "127.0.0.1"):
    """The additional task: a single client works with the server over TCP."""
    case = build / "test_tcp"
    if case.exists():
        shutil.rmtree(case)
    case.mkdir(parents=True)
    shutil.copy2(build / "bin" / "Server.exe", case / "Server.exe")
    shutil.copy2(build / "bin" / "Client.exe", case / "Client.exe")

    port = free_tcp_port()
    server_input = (
        "employees.bin\n"
        "2\n"
        "1\nIvanov\n100\n"
        "2\nPetrov\n120\n"
        "2\n"
        f"{port}\n"
        "exit\n"
    )
    (case / "server_input.txt").write_text(server_input, encoding="ascii")

    with open(case / "server_input.txt", "r", encoding="ascii") as input_file, \
            open(case / "server_stdout.txt", "w", encoding="utf-8") as output_file:
        server = subprocess.Popen(
            [str(case / "Server.exe")],
            cwd=case,
            stdin=input_file,
            stdout=output_file,
            stderr=subprocess.STDOUT,
        )

        try:
            server_output_file = case / "server_stdout.txt"
            deadline = time.time() + 20.0
            while time.time() < deadline:
                text = server_output_file.read_text(encoding="utf-8",
                                                    errors="replace")
                if "listening on" in text:
                    break
                if server.poll() is not None:
                    raise AssertionError("TCP server exited before listening")
                time.sleep(0.05)
            else:
                raise AssertionError("TCP server did not start listening")

            client_input = (
                "2\n"
                f"{host}\n"
                f"{port}\n"
                "2\n999\n"
                "2\n1\n1\n"
                "1\n1\nNetUser\n55\n1\n1\n"
                "2\n1\n1\n"
                "0\n"
            )
            client = subprocess.run(
                [str(case / "Client.exe")],
                cwd=case,
                input=client_input,
                text=True,
                capture_output=True,
                timeout=60,
            )
            server.wait(timeout=30)
        except BaseException:
            server.kill()
            server.wait(timeout=10)
            raise

    server_output = (case / "server_stdout.txt").read_text(
        encoding="utf-8", errors="replace")
    client_output = client.stdout

    assert_true(client.returncode == 0, f"TCP client failed: {client.stderr}")
    assert_true("TCP client connected from" in server_output,
                "the server did not accept the TCP connection")
    assert_true("--- Created binary file" in server_output and
                "--- Modified binary file" in server_output,
                "the TCP server did not print the files")
    assert_true("The TCP client has finished." in server_output,
                "the TCP server did not wait for the client")
    assert_true("Server stopped." in server_output,
                "the TCP server did not stop after the console command")

    assert_true("Server error: Record with this ID was not found." in
                client_output,
                "the TCP client did not report a missing record")
    assert_true(client_output.count("Record received from the server") >= 3,
                "the TCP client did not perform all requested operations")
    assert_true("The record was successfully updated." in client_output,
                "the TCP client did not commit the modified record")
    assert_true("Access to the record finished." in client_output,
                "the TCP client did not release access by a console command")
    assert_true("NetUser" in client_output and "55.00" in client_output,
                "the TCP client did not read back the committed data")

    final = read_employees(case / "employees.bin")
    assert_true(final == [(1, "NetUser", 55.0), (2, "Petrov", 120.0)],
                f"unexpected final file contents: {final}")


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--build", type=Path,
                        default=Path(__file__).resolve().parents[1] / "build")
    parser.add_argument("--tcp-host", default="127.0.0.1",
                        help="server address used by the TCP test")
    args = parser.parse_args()
    build = args.build.resolve()

    for required in ["bin/Server.exe", "client_launcher.exe", "bin/Client.exe"]:
        if not (build / required).exists():
            raise SystemExit(f"missing build artifact: {build / required}")

    concurrency_scenarios = {
        "s1_reader_hold.scenario": (
            "1\n2\n1\n@sleep 1500\n@mark release\n1\n0\n"
        ),
        "s2_reader_join.scenario": (
            "1\n@sleep 300\n2\n1\n@sleep 300\n@mark release\n1\n0\n"
        ),
        "s3_writer_one.scenario": (
            "1\n@sleep 600\n1\n1\n@sleep 1200\nWriterOne\n200\n1\n@mark finish\n1\n0\n"
        ),
        "s4_reader_blocked.scenario": (
            "1\n@sleep 1800\n2\n1\n@mark release\n1\n0\n"
        ),
        "s5_writer_two.scenario": (
            "1\n@sleep 2000\n1\n1\n@sleep 300\nWriterTwo\n250\n1\n@mark finish\n1\n0\n"
        ),
        "s6_record_two.scenario": (
            "1\n@sleep 200\n1\n2\n@sleep 300\nSecondRec\n77\n1\n@mark finish\n1\n0\n"
        ),
    }
    concurrency_input = (
        "employees.bin\n"
        "3\n"
        "1\nIvanov\n100\n"
        "2\nPetrov\n120\n"
        "3\nSidorov\n90\n"
        "1\n"
        "6\n"
        "wrong\n"
        "exit\n"
    )

    print("[TEST] readers-writer lock unit test")
    subprocess.run([str(build / "rwlock_test.exe")], check=True)

    print("[TEST] six concurrent clients")
    case, output, logs = run_case(
        build, "concurrency", None, concurrency_scenarios, concurrency_input, 6)
    check_concurrency(case, output, logs)
    print("       passed")

    solo_scenarios = {
        "solo.scenario": (
            "1\n2\n999\n"
            "2\n1\n1\n"
            "1\n1\n@sleep 300\nSolo\n42\n1\n1\n"
            "2\n1\n1\n"
            "0\n"
        )
    }
    solo_input = (
        "employees.bin\n"
        "2\n"
        "1\nIvanov\n100\n"
        "2\nPetrov\n120\n"
        "1\n"
        "1\n"
        "exit\n"
    )

    print("[TEST] single client: errors, read, modify, commit, repeated loop")
    case, output, logs = run_case(
        build, "single", None, solo_scenarios, solo_input, 1)
    check_single_client(case, output, logs)
    print("       passed")

    print("[TEST] additional task: one client over TCP on the network")
    check_tcp_network(build, args.tcp_host)
    print("       passed")

    print("\nALL LAB 5 TESTS PASSED")


if __name__ == "__main__":
    main()
