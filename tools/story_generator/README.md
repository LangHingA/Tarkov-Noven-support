# 剧情主线参考数据 / Story reference data

使用 `python -X utf8 -B tools/story_generator/generate.py` 从本地 source.json 确定性生成 assets/data/story 下的独立任务目录。
source.json 仅提取社区快照的剧情章节及目标，保留章节顺序和目标身份，不复制页面代码或地图图像。

来源 https://tarkovtaskmap.github.io/tasks/story/ ，上游 https://tarkov.dev 。
原始快照 https://raw.githubusercontent.com/tarkovtaskmap/tarkovtaskmap.github.io/main/data-snapshot.js ，快照日期 2026-12-06。
来源页面将任务数据标注为 CC BY-NC-SA 4.0，保留来源与非商业、相同方式共享条件。
许可全文 https://creativecommons.org/licenses/by-nc-sa/4.0/ 。

中文仅采用 dev-locales.json 中能匹配的 tarkov.dev 英中条目，不使用自行翻译的章节名称。
2026-12-14 核对 tasks_en 和 tasks_zh 未匹配到这 10 个章节的中文名，因此章节名回退英文。部分目标文本可匹配到现有中文，其余回退英文。
dev-locales.json 保留查询地址、完整响应 SHA-256 和提取结果。目标保留 optional 标志。
PvE 使用同一份 PvP 参考数据，不表示已独立核验 PvE。
章节前置仅记录已核对的 Tour → Falling Skies → The Ticket。
主线尚未关联地图点位，因此显示无点位，章节完成状态可手动标记和撤销。
现有商人任务与主线分开显示，进度按模式和稳定任务 ID 保存。
