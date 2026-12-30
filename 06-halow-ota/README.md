# Confirming an application update over Wi-Fi HaLow

[English article](ARTICLE.md) · [한국어 아티클](ARTICLE.ko.md) · [Cover](cover.png)

What can the sender, receiver, installer and running application each observe? A C11 model follows one STM32N6 application offer across a reset.

## Reading order

1. Read [the decision record](ADR.md) for the assumptions behind a fresh version report.
2. Run [ota.c](ota.c). Follow the evidence added by `main` and inspect the strict length check in `review`.

## Build and run

From the repository root, use a POSIX shell with GCC and mktemp. The program runs in a temporary directory.

```sh
cd 06-halow-ota
out=$(mktemp -d) || exit 1
gcc -std=c11 -Wall -Wextra -Werror ota.c -o "$out/ota" &&
"$out/ota"
```

Expected output with exit status zero follows. Any unexpected result prints an exclamation mark and makes the program exit with status one.

```text
current release -> NO UPGRADE
storage unavailable -> PREPARATION FAILED
pull failed -> REQUEST FAILED
short stream -> LENGTH ERROR
extra byte -> LENGTH ERROR
changed payload -> CRC MISMATCH
verified stream -> NO PENDING RECORD
reset requested -> RESET UNOBSERVED
copy rejected -> APPLY FAILED
silent App -> NO APP REPORT
old App -> OTHER VERSION
expected App -> VERSION CONFIRMED
```

The extra byte is a deliberate policy test. The last three observations share a successful copy. Only a report of the offered release closes the attempt.

## Where the analogy ends

The program supplies symbolic releases, tiny synthetic counts and an observed checksum verdict. It performs no networking, CRC calculation, publisher authentication, flash operation or reset. The final report belongs to the exercise. It does not establish an end-to-end result on hardware.
