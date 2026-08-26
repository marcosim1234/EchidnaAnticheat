<?php

declare(strict_types=1);

namespace echidna\network;

use pmmp\thread\ThreadSafeArray;
use pocketmine\snooze\SleeperHandlerEntry;
use pocketmine\snooze\SleeperNotifier;
use pocketmine\thread\Thread;
use Socket;

class EchidnaSocketThread extends Thread {
    private ?Socket $socket = null;

    /** @var ThreadSafeArray<int, string> */
    private ThreadSafeArray $inboundQueue;

    /** @var ThreadSafeArray<int, string> */
    private ThreadSafeArray $outboundQueue;

    public function __construct(
        private string $bindIp,
        private int $bindPort,
        private ThreadSafeArray $shared,
        private SleeperHandlerEntry $notifier
    ) {
        $this->outboundQueue = new ThreadSafeArray();
    }

    protected function onRun(): void {
        $socket = @socket_create(AF_INET, SOCK_DGRAM, SOL_UDP);
        if ($socket === false) {
            return;
        }

        if (!@socket_bind($socket, $this->bindIp, $this->bindPort)) {
            @socket_close($socket);
            return;
        }

        @socket_set_nonblock($socket);
        $this->socket = $socket;
        $notifier = $this->notifier->createNotifier();

        while (!$this->isKilled) {
            while (($rawOut = $this->outboundQueue->shift()) !== null) {
                if (strlen($rawOut) < 4) {
                    continue;
                }
                $header = unpack("vlen/nport", substr($rawOut, 0, 4));
                if ($header === false) {
                    continue;
                }
                $ipLen = $header["len"];
                $port = $header["port"];
                if (strlen($rawOut) < 4 + $ipLen) {
                    continue;
                }
                $ip = substr($rawOut, 4, $ipLen);
                $payload = substr($rawOut, 4 + $ipLen);
                @socket_sendto($this->socket, $payload, strlen($payload), 0, $ip, (int) $port);
            }

            // Receive inbound packets up to batch limit
            $hasInbound = false;
            $batchCount = 0;
            while ($batchCount < 64) {
                $buffer = "";

                $bytes = @socket_recvfrom($this->socket, $buffer, 65535, 0, $fromIp, $fromPort);
                if ($bytes === false || $bytes <= 0 || $buffer === "") {
                    break;
                }

                assert($fromIp !== null && $fromPort !== null, "Cant be null if we got a buffer");

                $this->shared[] = pack("vn", strlen($fromIp), (int) $fromPort) . $fromIp . $buffer;
                $hasInbound = true;
                ++$batchCount;
            }

            if ($hasInbound) {
                $notifier->wakeupSleeper();
            }

            // Efficient sleep using socket_select (20ms timeout)
            $read = [$this->socket];
            $write = null;
            $except = null;
            @socket_select($read, $write, $except, 0, 20000);
        }

        if ($this->socket !== null) {
            @socket_close($this->socket);
            $this->socket = null;
        }
    }

    public function pushOutbound(string $ip, int $port, string $payload): void {
        $this->outboundQueue[] = pack("vn", strlen($ip), $port) . $ip . $payload;
    }
}
