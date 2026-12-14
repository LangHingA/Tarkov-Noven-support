# 截图定位 / Screenshot location

在地图页选中本局地图并展开任一楼层。打开 PvE 右侧的「实时地图」开关，显示「等待游戏截图」后使用游戏内设置的原生截图键。截图后小地图放大并以蓝白圆点标示上一次有效位置。再次点击同一按钮可关闭。返回楼层总览、更换地图或切换 PvP/PvE 时自动关闭。

置顶地图支持鼠标穿透，切换到其他页面或最小化主窗口后继续显示。默认右上角 320 像素，旧版的角落和尺寸设置会保留到首次确认调整。小地图跟随游戏客户区跨屏移动，位置相对客户区左上角保存。游戏最小化时隐藏，恢复后重新显示。未检测到游戏时，在 Noven 所在的显示器预览。建议使用无边框或窗口化模式。

在设置页选择「调整位置」或「调整大小」。调整时，仅在游戏客户区内（预览时为 Noven 所在显示器）覆盖 50% 透明的黑色遮罩并拦截点击。拖动地图内部改变位置，拖动边框调整宽或高，拖动四角可同时改变宽高。最小尺寸为 180 × 140 像素。点击地图中央的「确认」保存，点击「取消」或按 Esc 放弃本次调整。可以在实时地图关闭时预先调整。

程序每 250 毫秒检查一次 Windows 文件名变更通知。只在本机读取系统文档目录下 `Escape from Tarkov/Screenshots` 中的文件名和文件信息，不读取、上传或清理图片。启动前已有文件不会定位。Steam 截图和普通系统截图缺少所需字段。

原生文件名不含地图 ID。选错地图也可能得到看似有效的位置。定位按当前地图投影换算 X/Z，并按已有楼层空间范围匹配 XYZ，缺少匹配时回落到主层。超出底图范围会清除旧标记。两次截图间不会推算移动。实际精度取决于底图校准和楼层数据。

## 验收 / Verification

在已有底图的地图上选择两处可辨认地标，分别截图，检查圆点和视口是否更新。跨楼层后再截图，核对自动选层。关闭后再次截图，确认视口不再跟随。自动化测试使用临时目录和样例文件名，不能证明实战位置精度。

Select the current map, open a floor and enable **Live map** next to PvE. In Settings, select Adjust position to drag the map or Adjust size to drag its edges and corners. Confirm saves the new bounds. Cancel or Esc discards the draft. The overlay remains visible while Noven is minimized. Use the game's native screenshot key. The blue marker shows the last captured position. Click the same control to stop. Filenames contain no map ID, so select the correct map manually. No image content is read or uploaded.
