**CPU while idle and while playing** — % of one core, median. Playing = blocks paced like a 512-sample buffer at 48 kHz. Lower is better.

| | Develop | Tempo mapping |
|---|---:|---:|
| Idle | 0 | 0 |
| 8 warped audio tracks | 9.4 | 7.3 |

**Offline render (bounce) time** — ms per second of audio, median. Lower is faster.

| | Develop | Tempo mapping |
|---|---:|---:|
| 8 audio tracks | 21.5 | 21.5 |
| 32 audio tracks | 41.4 | 42.1 |
| 8 warped audio tracks | 20.5 | 21.1 |

**CPU work during an offline render** — CPU ms per second of audio, median. Lower uses less energy.

| | Develop | Tempo mapping |
|---|---:|---:|
| 8 audio tracks | 162 | 152 |
| 32 audio tracks | 619 | 611 |
| 8 warped audio tracks | 145 | 133 |

<details><summary>Machine and builds</summary>

```
os: Microsoft Windows 11 Pro (10.0.26300)
cpu: AMD Ryzen 9 7900X 12-Core Processor            , 24 threads
runs: 3 interleaved per build and scenario
build: before=43df994 (develop)
build: after=e0ede30 (interactive tempo mapping)
mapped scenario: 8 RePitch warped audio tracks at the same tempo map. Baseline manually edits tempo points and stretches audio. Feature build commits a 250 ms beat-8 remap and preserves original playback.
```
</details>
