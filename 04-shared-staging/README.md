# Sharing a download area between USB and wireless updates

[English article](ARTICLE.md) · [한국어 아티클](ARTICLE.ko.md) · [Cover](cover.png)

Two receivers can agree on the same application and still fail during replacement. This STM32N6 note follows the candidate through one common installer.

## Reading order

1. Read [the decision record](ADR.md) to compare direct writes and private or shared staging.
2. Run [staging.c](staging.c). Compare the first two probes, then watch the two destination strings when the write budget runs out.

## Build and run

From the repository root, use a POSIX shell with GCC and mktemp. The program runs in a temporary directory.

```sh
cd 04-shared-staging
out=$(mktemp -d) || exit 1
gcc -std=c11 -Wall -Wextra -Werror staging.c -o "$out/staging" &&
"$out/staging"
```

Expected output with exit status zero follows. Any unexpected result prints an exclamation mark and makes the program exit with status one.

```text
USB -> APPLIED, App=new Data=old pending=no
radio -> APPLIED, App=new Data=old pending=no
radio -> PARTIAL COPY, App=nld Data=old pending=yes
radio -> INCOMPLETE, App=old Data=old pending=no
radio -> LENGTH REJECTED, App=old Data=old pending=yes
radio -> LENGTH REJECTED, App=old Data=old pending=yes
radio -> TARGET REJECTED, App=old Data=old pending=yes
radio -> TARGET REJECTED, App=old Data=old pending=yes
radio -> APPLIED, App=old Data=new pending=no
```

The words are fictional byte patterns. A short write leaves `nld` in the App destination. The checks compare both full strings, the verdict and the pending flag. Length failures exercise a short receipt and an oversized candidate. Target failures cover an unknown format and conflicting intent.

## Where the analogy ends

The source field labels a completed or incomplete record. No transport runs. The target check compares labels only, so a loader image packaged with an application header and a matching intent would be accepted. Three payload characters stand in for bounded content. The model writes over old characters without erasing. Real erase operations can disturb a larger area. No persistent state, power interruption, retry guarantee or automatic rollback is simulated.
