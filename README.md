# fanotify를 이용한 파일 접근 제어 프로그램

## 1. 개요

이 프로그램은 Linux의 `fanotify` API를 사용하여 특정 마운트 지점 내 파일 접근을 감시하고, 설정 파일(`config.json`)에 명시된 프로세스의 파일 접근을 **차단**하는 C++ 애플리케이션입니다.

## 2. 요구사항

- **운영체제**: `fanotify`를 지원하는 Linux 배포판
- **커널 버전**: **5.1 이상** (파일 접근 차단 기능을 위해 필수)
- **컴파일러**: `g++` (C++11 지원)

## 3. 설정 (`config.json`)

프로그램의 동작을 제어하기 위해 `config.json` 파일을 설정해야 합니다.

```json
{
  "mount_point": "/",
  "blacklist": [
    "/usr/bin/cat",
    "/bin/cat"
  ]
}
```

- **`mount_point`**: 감시할 마운트 지점의 경로를 지정합니다.
- **`blacklist`**: 파일 접근을 차단할 프로세스의 전체 경로를 배열 형태로 지정합니다.

## 4. 컴파일

`Makefile`이 포함되어 있으므로, 다음 명령어를 사용하여 프로그램을 컴파일할 수 있습니다.

```bash
make
```

컴파일이 성공하면 `fanotify_ac`라는 실행 파일이 생성됩니다.

## 5. 실행

`fanotify`는 루트 권한이 필요하므로, `sudo`를 사용하여 프로그램을 실행해야 합니다.

```bash
sudo ./fanotify_ac
```

프로그램이 실행되면 설정된 마운트 지점을 감시하며 파일 접근을 차단하기 시작합니다.

## 6. 사용 예시

1.  `config.json` 파일에 `/usr/bin/cat`을 블랙리스트로 추가합니다.
2.  `make` 명령어로 프로그램을 컴파일합니다.
3.  `sudo ./fanotify_ac` 명령어로 프로그램을 실행합니다.
4.  새로운 터미널 창에서 `cat` 명령어로 아무 파일이나 읽으려고 시도합니다.

    ```bash
    cat /etc/hosts
    ```

5.  다음과 같이 **"Permission denied" (권한 거부)** 메시지가 출력되며 파일 내용을 볼 수 없습니다.

    ```
    cat: /etc/hosts: Permission denied
    ```

6.  `fanotify_ac`가 실행 중인 터미널에는 다음과 같이 `cat` 프로세스의 접근이 차단되었음을 알리는 로그가 출력됩니다.

    ```
    DENY access for /usr/bin/cat (PID: 12345)
    ```
