import matplotlib.pyplot as plt
import matplotlib as mpl

mpl.rcParams["font.family"] = "Apple SD Gothic Neo"
mpl.rcParams["axes.unicode_minus"] = False

structures = ["비정렬 배열", "정렬 배열", "BST", "해시 테이블"]
colors = ["#2a78d6", "#1baf7a", "#eda100", "#008300"]  # 고정 슬롯 순서

features = ["집계(삽입)", "단어 탐색", "단어 정렬", "빈도 정렬", "빈도 탐색"]
data = {  # ms, 구조별 [집계, 단어탐색, 단어정렬, 빈도정렬, 빈도탐색]
    "비정렬 배열": [280.025, 92.359, 1.574, 1.378, 0.003],
    "정렬 배열":   [16.749, 1.395, 0.003, 1.284, 0.003],
    "BST":         [11.255, 1.896, 0.079, 1.324, 0.003],
    "해시 테이블": [4.916, 0.394, 1.556, 1.365, 0.003],
}

def fmt(v):
    return f"{v:.3f}" if v < 0.1 else f"{v:.2f}" if v < 10 else f"{v:.1f}"

fig, axes = plt.subplots(2, 3, figsize=(11.5, 6.2), facecolor="#fcfcfb")
axes = axes.flatten()

for i, feat in enumerate(features):
    ax = axes[i]
    ax.set_facecolor("#fcfcfb")
    vals = [data[s][i] for s in structures]
    y = range(len(structures))[::-1]
    ax.barh(y, vals, height=0.55, color=colors, zorder=3)
    ax.set_yticks(list(y))
    ax.set_yticklabels(structures if i % 3 == 0 else [""] * 4,
                       fontsize=10, color="#0b0b0b")
    ax.set_title(feat, fontsize=12, color="#0b0b0b", fontweight="bold",
                 loc="left", pad=8)
    # 값 라벨(직접 표기) — 막대 끝 바깥
    vmax = max(vals)
    ax.set_xlim(0, vmax * 1.30)
    for yy, v in zip(y, vals):
        ax.text(v + vmax * 0.03, yy, fmt(v), va="center", ha="left",
                fontsize=9.5, color="#52514e")
    # 축·그리드 정리: 값 라벨이 수치를 담당하므로 x축 눈금 제거
    ax.set_xticks([])
    for spine in ["top", "right", "bottom"]:
        ax.spines[spine].set_visible(False)
    ax.spines["left"].set_color("#c3c2b7")
    ax.tick_params(length=0)

axes[5].axis("off")  # 여섯 번째 칸은 비움

fig.suptitle("자료구조별 단어 빈도 카운터 성능 비교", x=0.06, y=0.985,
             ha="left", fontsize=15, fontweight="bold", color="#0b0b0b")
fig.text(0.06, 0.925,
         "단위: ms, 낮을수록 좋음 · 패널별 개별 척도 · 73,857 단어 / 고유 8,199개 · 탐색은 10회 반복 평균",
         fontsize=10, color="#898781")
fig.tight_layout(rect=[0.02, 0, 1, 0.90])
fig.savefig("../assets/benchmark.png",
            dpi=200, facecolor="#fcfcfb", bbox_inches="tight")
print("saved")
