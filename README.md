# Word Frequency Counter

텍스트 파일에서 단어 빈도를 분석하고 통계를 제공하는 C 기반 커맨드라인 도구

## 개요

| 항목 | 내용 |
|:---:|:---|
| 프로젝트 | 자료구조 개인 과제 |
| 목적 | Word Frequency Counter 프로그램 개발 |
| 언어 | C |
| 플랫폼 | Ubuntu Linux |
| 빌드 | Makefile |

---

## 1. 요구사항 분석 (Requirement Analysis)

### 1.1. 기능적 요구사항 (Functional Requirements)

| ID | 기능 | 상세 내용 |
|:---:|:---:|:---|
| FR-1 | 인자 처리 | 인자 개수가 2개가 아닌 경우 사용법 메시지 출력 후 종료 (`exit code 1`)<br>`search_freq`가 정수로 파싱되지 않거나 ≤0인 경우 에러 메시지 출력 후 종료 (`exit code 2`) |
| FR-2 | 파일 열기 | 지정된 경로(`../words/tom-word-list.txt`)에서 텍스트 파일을 읽음 |
| FR-3 | 빈도 누적 | 공백 기준 토큰화를 통해 단어별 출현 횟수 집계 |
| FR-4 | P1 출력 | 전체 단어 수(합계)와 고유 단어 수 출력 |
| FR-5 | P2 출력 | 단어(키) 기준 오름차순 정렬 후 상위/하위 10개 단어·빈도 출력<br>지정 단어 존재 시 해당 단어와 빈도 출력, 미존재 시 안내 메시지 출력 |
| FR-6 | P3 출력 | 빈도 기준 내림차순 정렬 후 상위/하위 10개 빈도·단어 출력<br>지정 빈도와 일치하는 모든 단어 출력, 미존재 시 안내 메시지 출력 |

#### 용어 정의

**파싱 (Parsing)**
- 문자열을 구조적으로 분석하여 정해진 문법이나 규칙에 따라 의미를 해석하는 과정
- 본 프로그램에서는 명령행 인자를 정수로 변환하는 작업에 해당

**토큰화 (Tokenization)**
- 텍스트를 의미 있는 단위(토큰)로 분리하는 작업
- 본 프로그램에서는 공백 기준 단어 수준 토큰화를 수행

### 1.2. 비기능적 요구사항 (Non-functional Requirements)

| ID | 항목 | 상세 내용 |
|:---:|:---:|:---|
| NFR-1 | 실행 환경 | Ubuntu Linux 서버에서 컴파일 및 실행 가능 |
| NFR-2 | 성능 | 1분 이내 처리 완료, 최소 O(n log n) 정렬 알고리즘 사용 |
| NFR-3 | 현지화 | 모든 출력 메시지는 한글로 표시 |
| NFR-4 | 유지보수성 | Makefile을 통한 빌드(`make`) 및 정리(`make clean`) 지원 |
| NFR-5 | 유연성 | 명령행 인자를 통한 탐색 조건 동적 지정 |
| NFR-6 | 안정성 | 잘못된 입력에 대해 명확한 오류 메시지와 지정된 종료 코드 반환 |

### 1.3. 유스 케이스 (Use Cases)

| UC | 시나리오 | 설명 |
|:---:|:---:|:---|
| UC-1 | 잘못된 인자 처리 | 인자 개수 불일치 시 사용법 메시지 출력 후 종료 |
| UC-2 | 단어 카운팅 및 출력 | 파일에서 단어 집계 후 P1, P2, P3 섹션별 결과 출력 |
| UC-3 | 단어 탐색 | 지정 단어의 빈도 조회 및 출력 |
| UC-4 | 빈도 탐색 | 지정 빈도에 해당하는 모든 단어 조회 및 출력 |

---

## 2. 설계 (Design)

### 아키텍처 개요

![프로그램 흐름도](assets/flowchart.png)

프로그램은 다음 세 단계로 구성된다.

1. **인자 처리**: 명령행 인자 검증 및 파싱
2. **단어 집계**: 텍스트 파일 읽기 및 빈도 누적
3. **정렬 및 탐색**: 정렬 기준별 결과 출력 및 검색

### 2.1. 인자 처리 모듈

| 구성요소 | 설명 |
|:---:|:---|
| 역할 | `search_word`(탐색 단어), `search_freq`(탐색 빈도)를 명령행 인자로 수신 및 유효성 검증 |
| argc/argv 검사 | 인자 개수 확인 |
| 빈도 파싱 | `atoi()`를 통한 정수 변환 및 양수 검증 |
| 에러 처리 | 한글 메시지 출력 후 지정 종료 코드 반환 |

### 2.2. 단어 집계 모듈

| 구성요소 | 설명 |
|:---:|:---|
| 역할 | 텍스트 파일(`tom-word-list.txt`)을 읽어 단어별 빈도 집계 |
| 파일 I/O | `fopen()` 후 공백 단위로 단어 추출 |
| 자료구조 | 해시 테이블 (word: key, count: value) |
| 시간복잡도 | 탐색/삽입 평균 O(1) |
| 집계 결과 | 전체 단어 수: 74,388개 / 고유 단어 수: 8,043개 |

#### 자료구조 선택: 해시 테이블

해시 테이블을 선택한 이유는 다음과 같다.

- 키-값 쌍 저장에 최적화된 구조
- O(1) 평균 시간복잡도의 빠른 검색 성능
- 단어(키)와 빈도(값) 매핑에 적합

C 언어는 해시 테이블을 기본 제공하지 않으므로, 외부 라이브러리를 활용한다.

#### uthash 라이브러리

[uthash](https://troydhanson.github.io/uthash)는 헤더 파일만으로 사용 가능한 경량 해시 테이블 라이브러리이다.

**주요 매크로**

| 매크로 | 용도 | 설명 |
|:---|:---:|:---|
| `UT_hash_handle hh` | 핸들 정의 | 해시 테이블 연결을 위한 핸들 |
| `HASH_FIND_STR()` | 탐색 | 문자열 키로 엔트리 검색, 미존재 시 NULL 반환 |
| `HASH_ADD_KEYPTR()` | 삽입 | 새 엔트리를 테이블에 추가 |
| `HASH_COUNT()` | 개수 조회 | 테이블 내 총 엔트리 수 반환 |
| `HASH_ITER()` | 순회 | 모든 엔트리를 반복 순회 |

### 2.3. 정렬 및 탐색 모듈

| 정렬 기준 | 구현 | 동작 |
|:---:|:---:|:---|
| 단어 오름차순 | `qsort(..., cmp_word_asc)` | 상위/하위 10개 출력, `HASH_FIND_STR`로 단어 탐색 |
| 빈도 내림차순 | `qsort(..., cmp_freq_desc)` | 상위/하위 10개 출력, 배열 순회로 빈도 탐색 |

- **정렬**: 표준 라이브러리 `qsort()`와 사용자 정의 비교 함수 사용
- **탐색**: 해시 테이블 매크로 및 선형 순회 활용

---

## 3. 구현 (Implementation)

### 3.1. 데이터 구조 정의

```c
typedef struct {
    char *word;           // 키: 단어 문자열
    int count;            // 값: 출현 빈도
    UT_hash_handle hh;    // uthash 핸들
} WordEntry;
```

### 3.2. 비교 함수

```c
// 단어 기준 오름차순 정렬
int cmp_word_asc(const void *a, const void *b) {
    return strcmp((*ea)->word, (*eb)->word);
}

// 빈도 기준 내림차순 정렬 (동점 시 단어 기준)
int cmp_freq_desc(const void *a, const void *b) {
    return eb->count - ea->count;
}
```

### 3.3. 인자 처리

```c
// 인자 개수 검증
if (argc != 3) return 1;

// 빈도 파싱 및 유효성 검증
int search_freq = atoi(argv[2]);
if (search_freq <= 0) return 2;
```

### 3.4. 단어 집계

```c
FILE *fp = fopen(FILE_PATH, "r");

// 토큰 처리
total_words++;
HASH_FIND_STR(table, token, e);
if (e) {
    e->count++;
} else {
    HASH_ADD_KEYPTR(hh, table, e->word, strlen(e->word), e);
}

fclose(fp);
unique_words = HASH_COUNT(table);
```

### 3.5. 정렬 및 탐색

```c
// 단어 기준 정렬 (P2)
qsort(arr, unique_words, sizeof(*arr), cmp_word_asc);
for (idx = 0; idx < limit; ++idx) { /* 상위 10개 출력 */ }
for (idx = unique_words - limit; idx < unique_words; ++idx) { /* 하위 10개 출력 */ }
HASH_FIND_STR(table, search_word, found_word);

// 빈도 기준 정렬 (P3)
qsort(arr, unique_words, sizeof(*arr), cmp_freq_desc);
for (idx = 0; idx < unique_words; ++idx) {
    if (arr[idx]->count == search_freq) { /* 일치하는 빈도 출력 */ }
}
```

---

## 4. 테스트 (Testing)

### 테스트 케이스

| TC | 시나리오 | 기대 결과 | 검증 데이터 |
|:---:|:---|:---|:---|
| TC-1 | 잘못된 인자 개수 | 사용법 메시지 출력, exit code 1 | - |
| TC-2 | 단어 카운팅 | P1, P2, P3 섹션별 결과 출력 | 전체 74,388단어, 고유 8,043단어 |
| TC-3 | 단어 탐색 | 지정 단어의 빈도 출력 | 'beautiful': 8, 'Tom': 806 |
| TC-4 | 빈도 탐색 | 해당 빈도의 모든 단어 출력 | 빈도 33: lost, mean, sleep, try<br>빈도 55: Potter, another, make, till |
| TC-5 | 성능 측정 | 1분 이내 완료 | real 0m0.035s |

### 4.1. 예외 처리 검증

![예외 처리 테스트](assets/exception-handling.png)

테스트 항목:
- 인자 개수 불일치
- 정수로 파싱 불가능한 빈도값
- 음수 또는 0인 빈도값

### 4.2. 테스트 케이스 1: `./wordCount beautiful 33`

```bash
time ./wordCount beautiful 33
```

![테스트 결과 1-1](assets/test-1.png)
![테스트 결과 1-2](assets/test-2.png)

### 4.3. 테스트 케이스 2: `./wordCount Tom 55`

```bash
time ./wordCount Tom 55
```

![테스트 결과 2-1](assets/test-3.png)
![테스트 결과 2-2](assets/test-4.png)

---

## 5. 회고 (Retrospective)

### 5.1. 요구사항 분석의 중요성

**적용 동기**: 복잡한 프로그램일수록 체계적인 요구사항 정의가 필수적이라는 점을 인식

**효과**
- 개발 전 명확한 목표 설정으로 시행착오 최소화
- 요구사항-설계-구현-테스트 간 추적성(Traceability) 확보
- 예외 상황 사전 식별 및 대응 가능

### 5.2. 오픈소스 라이브러리 활용

**적용 동기**: 검증된 라이브러리 활용을 통한 개발 효율성 향상

**효과**
- uthash 라이브러리 도입으로 해시 테이블 구현 시간 절감
- 안정적이고 최적화된 코드 활용 가능

### 5.3. 자료구조 선택의 영향

**적용 동기**: 문제 특성에 맞는 최적의 자료구조 선정

**성능 비교**

| 자료구조 | 시간복잡도 (탐색) | 실제 실행 시간 |
|:---:|:---:|:---:|
| 해시 테이블 | O(1) | 0.03초 |
| 기타 구조 | O(n) 이상 | 1초 이상 |

**교훈**: 자료구조 선택이 성능에 미치는 영향이 30배 이상 차이를 발생시킬 수 있음

### 5.4. 향후 개선 방향

- 실행 환경 호환성 검증 강화
- 기능 구현 이후 성능 최적화 검토
- 코드 품질 및 유지보수성 개선
