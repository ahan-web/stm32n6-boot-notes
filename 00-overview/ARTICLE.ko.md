# STM32N6 개발은 왜 기존 MCU 프로그래밍보다 SoC 초기 구동에 더 가깝게 느껴졌을까요?

[English](ARTICLE.md) · [한국어](ARTICLE.ko.md) · [README](../README.md) · [개요 ADR (영문)](ADR.md)

![CPU의 명령어 인출과 설정 쓰기, NPU의 가중치 읽기가 외부 NOR 컨트롤러 하나를 공유하는 구조](cover.png)

*설정 하나를 저장하고 싶었습니다. 코드가 들어 있는 플래시 칩에 데이터를 쓰는 동안에도 CPU가 다음 명령어를 가져올 수 있을까요?*

제가 사용한 STM32N6에서는 부팅 이미지와 설정을 외부 NOR 플래시 칩 하나에 함께 저장했습니다. 설정 전용 섹터를 따로 뒀지만 초기 빌드에서는 설정을 쓰는 쪽과 명령어를 가져오는 프로세서가 같은 컨트롤러를 사용했습니다.

두 번째 단계의 부트로더와 애플리케이션을 RAM에서 실행하도록 바꿨습니다. 명령어를 가져오는 문제는 이걸로 해결했습니다. 그런데 한 빌드에서는 추론이 끝난 뒤에도 컨트롤러가 설정 드라이버에서 예상하지 못한 모드로 남아 있었습니다. 설정 저장이 왜 실패했는지 이해하려면 신경망이 가중치를 어디에서 읽어 오는지 알아내야 했습니다.

보고 주기 설정 문제를 파고들다 메모리 컨트롤러까지 살펴본 과정이 제가 말하는 SoC 초기 구동입니다. 조사의 실마리가 됐던 질문별로 글 20편을 묶었습니다. 설정 저장 문제를 따라가고 싶다면 17편부터 읽어 보세요.

## 보드가 조용해졌을 때 누가 제어권을 갖고 있었을까요?

**01 · [STM32N6 부팅 중 RIF 설정은 누가 맡아야 할까요?](../01-rif-ownership/ARTICLE.ko.md)** · [LinkedIn 원문](https://www.linkedin.com/pulse/who-owns-rif-configuration-during-stm32n6-boot-youngwook-kim-xg22c/)

애플리케이션에 남은 빈 설정 훅을 단서로 버스 마스터와 그 타깃의 접근 권한을 설정한 로더까지 거슬러 올라갔습니다.

**02 · [STM32N6에서 RAM에 올린 애플리케이션의 실행은 누가 확인할 수 있을까요?](../02-ram-handoff/ARTICLE.ko.md)** · [LinkedIn 원문](https://www.linkedin.com/pulse/who-can-confirm-ram-handoff-stm32n6-youngwook-kim-qblhc/)

로더의 마지막 메시지부터 애플리케이션의 첫 하트비트까지 어떤 작업이 남아 있는지 따라가 봤습니다.

**09 · [애플리케이션에서 폴트가 났을까요? 아니면 이번에 곧바로 ROM DFU로 부팅됐을까요?](../09-boot-evidence/ARTICLE.ko.md)** · [LinkedIn 원문](https://www.linkedin.com/pulse/did-application-fault-boot-go-straight-rom-dfu-youngwook-kim-zyizc/)

예전 폴트 기록을 엉뚱한 부팅의 원인으로 해석하지 않도록 리셋을 경계로 부팅 시도를 나눴습니다.

**14 · [다음 부팅에서 워치독 리셋에 관해 무엇을 알 수 있을까?](../14-watchdog-checkpoint/ARTICLE.ko.md)**

저장된 체크포인트를 보면 감시 스레드가 어디까지 실행됐는지 알 수 있어도 작업 스레드가 멈춘 사실은 드러나지 않을 수 있습니다.

## 업데이트 후 무엇이 남았을까요?

**03 · [STM32N6 부트로더, YMODEM 제안에서 USB DFU 채택까지](../03-usb-dfu/ARTICLE.ko.md)** · [LinkedIn 원문](https://www.linkedin.com/pulse/from-ymodem-proposal-usb-dfu-stm32n6-bootloader-youngwook-kim-3s5ac/)

업데이트 버튼에서 출발해 실제로 시험할 수 있는 USB 전송까지 추적했습니다.

**04 · [STM32N6의 USB·무선 업데이트가 하나의 임시 저장 영역을 공유하는 방식](../04-shared-staging/ARTICLE.ko.md)** · [LinkedIn 원문](https://www.linkedin.com/pulse/one-staging-area-usb-wireless-updates-stm32n6-youngwook-kim-wc7xc/)

모의 설치를 도중에 끊어 임시 저장 영역이 어떤 바이트를 보호하는지 살펴봤습니다.

**06 · [HaLow 펌웨어 업데이트 후 실제로 실행된 애플리케이션은 무엇일까요?](../06-halow-ota/ARTICLE.ko.md)** · [LinkedIn 원문](https://www.linkedin.com/pulse/which-application-came-back-after-halow-firmware-update-youngwook-kim-hvsrc/)

리셋 후 첫 세션에서 애플리케이션에 직접 버전을 묻고 싶은 이유를 설명합니다.

**07 · [다음 부팅 때 실제로 어떤 가중치를 썼을까요?](../07-model-bundle/ARTICLE.ko.md)** · [LinkedIn 원문](https://www.linkedin.com/pulse/which-weights-did-next-boot-actually-use-youngwook-kim-gfzzc/)

모델 업데이트 사례를 통해 선택한 가중치와 입력 데이터의 레이아웃이 서로 맞는지 따져 봤습니다.

**10 · [제 펌웨어가 기본값으로 부팅됐습니다. 저장해 둔 설정은 어디로 갔을까요?](../10-config-reader/ARTICLE.ko.md)** · [LinkedIn 원문](https://www.linkedin.com/pulse/my-firmware-booted-defaults-what-happened-saved-settings-kim-gzrqc/)

읽기 루틴이 예상하는 레이아웃이 다르면 전혀 손상되지 않은 레코드도 거부할 수 있습니다.

## 누구의 데이터가 언제 도착했을까요?

**05 · [DHCP부터 UART 링 버퍼까지, Wi-Fi HaLow 디버깅](../05-halow-receive/ARTICLE.ko.md)** · [LinkedIn 원문](https://www.linkedin.com/pulse/debugging-wi-fi-halow-from-dhcp-uart-ring-youngwook-kim-i9whc/)

장치가 보낸 데이터가 이미 서버에 도착한 상황에서 반대 방향으로 들어오는 줄바꿈 문자를 수신 버퍼 안에서 따라가 봤습니다.

**11 · [다른 계측기를 폴링하던 중 도착한 정상 RS-485 응답](../11-bus-discovery/ARTICLE.ko.md)**

뒤늦게 온 응답을 다음 요청과 대조해 어느 센서의 측정값으로 기록되는지 확인했습니다.

**12 · [첫 신경망 추론 결과가 나오기 전, 센서는 무엇을 보고해야 할까?](../12-window-fusion/ARTICLE.ko.md)**

샘플 이력을 따로 관리하는 센서 두 개에서 규칙에 따른 판정과 신경망 추론 결과를 추적했습니다.

**13 · [샘플은 하나씩 세고 정전 알림은 하나로 합치려는 이유](../13-blackout-flag/ARTICLE.ko.md)**

알림 두 건이 하나로 합쳐지면 어떤 정보가 사라지는지 따져 봤습니다.

**15 · [TCP 배치가 두 번 도착했습니다. 샘플에는 어느 시각을 기록해야 할까요?](../15-batch-time/ARTICLE.ko.md)**

시뮬레이션에서 확인 응답을 일부러 누락시키고 같은 샘플이 두 번째로 전달되는 과정까지 따라갔습니다.

## 다음 바이트는 어디에 둘 수 있을까요?

**17 · [내장 플래시가 없는 STM32N6에서 설정 저장을 위해 XIP 대신 RAM 적재 실행(LRUN)을 택한 이유](../17-xip-load-and-run/ARTICLE.ko.md)**

부팅 초기의 장애를 통해 플래시 매핑이 어떻게 사라질 수 있는지 알게 됐습니다. 그 경험을 바탕으로 간접 쓰기를 계획했습니다.

**18 · [STM32N6에서 다음 입력은 어느 SRAM 뱅크에 두는 게 좋을까?](../18-axi-memory/ARTICLE.ko.md)**

애플리케이션은 AXISRAM1에서 실행됐습니다. 신경망 컴파일러는 입력을 AXISRAM5에 배치했습니다. CPU는 언제 그 공간을 안전하게 재사용할 수 있을까요?

**20 · [가중치를 PSRAM으로 옮겼습니다. CPU MMU가 없는 STM32N6에서는 무엇을 바꿔야 했을까요?](../20-no-cpu-mmu/ARTICLE.ko.md)**

가중치를 NOR에서 PSRAM으로 옮길 때 함께 바꿔야 하는 자동 생성 코드의 참조를 추적하고, 이를 Linux 드라이버가 장치에 넘기는 주소와 비교했습니다.

## 무엇을 확인해야 추론이 제대로 동작했다고 믿을 수 있을까요?

**16 · [정확도 수치가 나오기 전에도 INT8 파이프라인을 시험할 수 있습니다](../16-int8-contract/ARTICLE.ko.md)**

정확도를 평가하기 전에 전처리를 검증할 수 있도록 입력 네 바이트를 손으로 계산했습니다.

**08 · [가중치는 PSRAM에 복사됐는데 왜 NPU 작업 완료를 계속 기다렸을까요?](../08-psram-completion/ARTICLE.ko.md)** · [LinkedIn 원문](https://www.linkedin.com/pulse/weights-reached-psram-why-npu-still-waiting-youngwook-kim-tki5c/)

CPU에서는 가중치를 읽을 수 있었습니다. 그래도 가속기의 캐시 설정과 대기 중인 스레드에 완료 사실이 전달되는 경로를 확인해야 했습니다.

**19 · [STM32N6에서 추론 완료를 기다렸습니다. CPU는 정말 Sleep 모드에 들어갔을까요?](../19-npu-clocks/ARTICLE.ko.md)**

대기 경로를 따라가 보니 ThreadX 세마포어에 이르렀습니다. 실제로 슬립 모드에 진입했는지, 클록 게이팅이 이뤄졌는지는 각각 따로 확인해야 했습니다.

저라면 NOR를 공유하던 빌드로 돌아가 한 번 더 시험해 보겠습니다. 보고 주기를 저장하고 추론을 실행한 뒤 다른 주기를 저장합니다. 재시작하기 전에 NOR 매핑을 확인하고 추론을 다시 실행하겠습니다. 가속기가 여전히 가중치를 읽을 수 있을까요? 그런 다음에야 재시작해서 어느 주기가 복원됐는지 확인하겠습니다. 두 번째 저장 직후 리셋하면 제가 찾던 바로 그 문제가 가려질 수 있습니다.
