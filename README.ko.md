# RenkuOS용 MacBook Touchpad

[English](README.md) · [한국어](README.ko.md) · [日本語](README.ja.md)

2010년형 MacBook7,1(USB 05ac:0236)의 원시 터치 좌표를 이용하는 터치패드
드라이버입니다. 한 손가락 이동, 탭 투 클릭, 물리 클릭, 버튼을 누른 채 하는
드래그, 두 손가락 세로·가로 스크롤, 세 손가락 가로 스와이프로 이전·다음
워크스페이스 전환을 지원합니다.

## 설치

```sh
pkgman add-repo https://pkgman.rainygirl.com/x86_64
pkgman refresh
pkgman install macbook_touchpad
```

설치 후 재부팅하세요. 저장소가 이미 등록돼 있다면 `add-repo`는 생략합니다.
Haiku 패키지 이름은 하이픈을 허용하지 않아 설치 이름은 `macbook_touchpad`입니다.

x86_64 RenkuOS `r1~beta6_hrev60072_269_dirty` 전용입니다. `macbook_fnkey`가
의존 패키지로 함께 설치되며 기존 기능 키·밝기 수정을 유지합니다. 다른 Mac
모델과 USB ID에는 적용하지 않습니다.

또는 명령 한 줄로 설치할 수도 있습니다. 아키텍처에 맞는 저장소를 알아서 고릅니다([설명](https://github.com/rainygirl/renkuos-rappmarket/blob/main/README.ko.md)):

```sh
curl -fsSL https://raw.githubusercontent.com/rainygirl/renkuos-rappmarket/main/install.sh | sh -s -- macbook_touchpad
```

## 세 손가락 스와이프

세 손가락을 패드 위에서 왼쪽이나 오른쪽으로 밀면 Ctrl+Alt+←/→처럼
워크스페이스가 바뀝니다. 손가락을 왼쪽으로 밀면 다음, 오른쪽으로 밀면 이전
워크스페이스로 갑니다. 약 13mm 이상 뚜렷하게 가로로 움직일 때만 반응하고,
한 번 밀면 한 번만 바뀝니다.

바꾸려면 `~/config/settings/kernel/drivers/macbook_touchpad` 파일을 만드세요.

```
three_finger_swipe off      # 워크스페이스 전환 끄기
swipe_direction reverse     # 손가락을 왼쪽으로: 이전 워크스페이스
```

바꾼 뒤 재부팅하세요. 스와이프는 합성 터치 데이터와 가상 머신에서만
시험했고, 실제 MacBook7,1 터치패드에서는 아직 확인하지 못했습니다.

## 제거

```sh
pkgman uninstall macbook_touchpad
```

제거 후 재부팅하세요. `macbook_fnkey`의 USB HID 모듈로 돌아갑니다. 설치와
제거 모두 자동으로 재부팅하지는 않습니다.

## 라이선스

MIT, [LICENSE](LICENSE) 참고.

## AI 사용 고지

MacBook Touchpad의 일부는 AI 코딩 도구(OpenAI Codex, Anthropic Claude)의
도움을 받아 개발했습니다. 모든 코드는 작성자가 검토하고 테스트했습니다.
