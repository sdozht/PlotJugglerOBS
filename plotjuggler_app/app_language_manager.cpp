/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#include "app_language_manager.h"

#include <memory>

#include <QApplication>
#include <QCoreApplication>
#include <QDir>
#include <QHash>
#include <QLibraryInfo>
#include <QSettings>
#include <QStringList>
#include <QTranslator>

namespace
{

constexpr const char* kUiLanguageKey = "Preferences::ui_language";
constexpr const char* kLanguageEnglish = "en";
constexpr const char* kLanguageChinese = "zh_CN";

QString normalizeLanguage(const QString& language)
{
  const auto normalized = language.trimmed().toLower();
  if (normalized == "zh" || normalized == "zh_cn" || normalized == "zh-hans" ||
      normalized == "zh_hans")
  {
    return QString::fromLatin1(kLanguageChinese);
  }
  return QString::fromLatin1(kLanguageEnglish);
}

class BuiltinTranslator final : public QTranslator
{
public:
  QString translate(const char* context, const char* source_text,
                    const char* disambiguation = nullptr, int n = -1) const override
  {
    Q_UNUSED(context);
    Q_UNUSED(disambiguation);
    Q_UNUSED(n);

    if (!source_text)
    {
      return {};
    }

    const auto it = translations().constFind(QString::fromUtf8(source_text));
    return (it == translations().cend()) ? QString() : it.value();
  }

private:
  static const QHash<QString, QString>& translations()
  {
    static const QHash<QString, QString> map = {
      { "PlotJuggler", "PlotJuggler" },
      { "File", "文件" },
      { "Data:", "数据:" },
      { "Add prefix", "添加前缀" },
      { "Merge data", "合并数据" },
      { "Layout:", "布局:" },
      { "Streaming", "流式接收" },
      { "Start", "开始" },
      { "Stop", "停止" },
      { "Buffer:", "缓冲:" },
      { "Publishers", "发布器" },
      { "Timeseries List", "时间序列列表" },
      { "Show point in plot", "在图中显示点值" },
      { "Keep the aspect ratio of XY plots", "保持 XY 图纵横比" },
      { "Speed:", "速度:" },
      { "Step size:", "步长:" },
      { "App", "应用" },
      { "Help", "帮助" },
      { "Tools", "工具" },
      { "Exit", "退出" },
      { "About", "关于" },
      { "Report a problem", "报告问题" },
      { "Report issue on GitHub", "在 GitHub 上报告问题" },
      { "Clear data points", "清空数据点" },
      { "Cheatsheet", "速查表" },
      { "Support PlotJuggler", "支持 PlotJuggler" },
      { "Clear", "清空" },
      { "Delete everything", "删除全部数据" },
      { "Preferences...", "首选项..." },
      { "Share the love", "分享项目" },
      { "Load StyleSheet", "加载样式表" },
      { "ColorMap Editor", "颜色映射编辑器" },
      { "Language", "语言" },
      { "English", "英文" },
      { "Chinese", "中文" },
      { "Preferences", "首选项" },
      { "Appearance", "外观" },
      { "Theme:", "主题：" },
      { "Light Theme", "浅色主题" },
      { "Dark Theme", "深色主题" },
      { "Tree view:", "树视图：" },
      { "enabled (using separator \"/\" in the name)", "启用（名称中使用 \"/\" 作为分隔符）" },
      { "OpenGL:", "OpenGL：" },
      { "enabled", "启用" },
      { "Float Precision:", "浮点精度：" },
      { "Skip Splash Screen on Startup:", "启动时跳过欢迎页：" },
      { "Behavior", "行为" },
      { "Reset plot zoom when:", "以下情况时重置图表缩放：" },
      { "Curve added to plot", "向图表添加曲线时" },
      { "Curve visibility toggled (in curves legend)", "切换曲线可见性时（图例中）" },
      { "Filters applied to curves", "对曲线应用滤波/变换后" },
      { "Curves color:", "曲线颜色：" },
      { "global color sequence", "全局颜色序列" },
      { "reset color sequence in each plot area", "每个绘图区重置颜色序列" },
      { "remember color", "记住颜色" },
      { "Export Plots:", "导出图表：" },
      { "Height", "高度" },
      { "Width", "宽度" },
      { "Mouse Interaction:", "鼠标交互：" },
      { "Swap pan/zoom mouse action modifiers", "交换平移/缩放的鼠标操作键" },
      { "Parsing", "解析" },
      { "Strict Truncation check (uncheck at your own risk)", "严格截断检查（取消勾选需自行承担风险）" },
      { "Plugins", "插件" },
      { "&Edit curves...", "编辑曲线(&E)..." },
      { "&Apply filter to data...", "对数据应用滤波/变换(&A)..." },
      { "&Split Horizontally", "水平拆分(&H)" },
      { "&Split Vertically", "垂直拆分(&V)" },
      { "&Remove ALL curves", "移除全部曲线(&R)" },
      { "&Zoom Out", "缩放到全局(&Z)" },
      { "&Zoom Out Horizontally", "横向缩放到全局" },
      { "&Zoom Out Vertically", "纵向缩放到全局" },
      { "&Save plot to file", "保存图表到文件(&S)" },
      { "&Save plots to file", "保存全部图表到文件(&S)" },
      { "&Copy", "复制(&C)" },
      { "&Paste", "粘贴(&P)" },
      { "&Copy image to clipboard", "复制图像到剪贴板" },
      { "&Flip Horizontal Axis", "翻转横轴" },
      { "&Flip Vertical Axis", "翻转纵轴" },
      { "&Show data statistics", "显示数据统计" },
      { "Change the tab name", "修改标签页名称" },
      { "New name:", "新名称：" },
      { "Missing name", "缺少名称" },
      { "The name of the curve is missing or exist already. Try again or abort.",
        "曲线名称为空或已存在。请重试或中止。" },
      { "Exception!", "异常" },
      { "Warning", "警告" },
      { "Warnings", "警告" },
      { "Continue", "继续" },
      { "XY Plot", "XY 图" },
      { "This is a [XY plot], you can not drop a timeseries here.\nTo convert this widget into a [timeseries plot], you must first remove all its curves.",
        "当前是 [XY 图]，不能拖入时间序列。\n若要切换成 [时间序列图]，请先移除当前全部曲线。" },
      { "This is a [timeseries plot], you can not drop XY scatter data here.\nTo convert this widget into a [XY plot], you must first remove all its curves.",
        "当前是 [时间序列图]，不能拖入 XY 散点数据。\n若要切换成 [XY 图]，请先移除当前全部曲线。" },
      { "You can not drag XY (scatter) data and timeseries into the same plot",
        "不能将 XY（散点）数据和时间序列拖到同一个图中" },
      { "The creation of the XY plot failed with the following message:\n %1",
        "创建 XY 图失败，原因如下：\n%1" },
      { "<font color=%1>name: %2<br>time:%3<br>value: %4</font>",
        "<font color=%1>名称: %2<br>时间:%3<br>数值: %4</font>" },
      { "State publishers stopped", "状态发布器已停止" },
      { "All the state publishers have been stopped because old data has been deleted.",
        "由于旧数据已被删除，所有状态发布器都已停止。" },
      { "Warning. Can't be undone.", "警告：此操作无法撤销。" },
      { "Do you want to remove the previously loaded data?\n", "是否删除此前加载的数据？\n" },
      { "Open Layout", "打开布局" },
      { "Save Layout options", "保存布局选项" },
      { "Save data source", "保存数据源" },
      { "the layout will remember the source of your data,\ni.e. the Datafile used or the Streaming Plugin loaded ?",
        "布局将记住当前数据来源，\n例如所使用的数据文件或已加载的流式插件。" },
      { "Save Scripts (transforms and colormaps)", "保存脚本（变换和颜色映射）" },
      { "Do you want the layout to save your Lua scripts?", "是否将 Lua 脚本保存到布局中？" },
      { "Remember!", "记住" },
      { "Press F10 to switch back to the normal view", "按 F10 可切换回普通视图" },
      { "Stop streaming to be able to delete the data", "请先停止流式接收，才能删除数据" },
      { "Open", "打开" },
      { "&Open", "打开(&O)" },
      { "Save", "保存" },
      { "&Save", "保存(&S)" },
      { "Save As", "另存为" },
      { "Cancel", "取消" },
      { "&Cancel", "取消(&C)" },
      { "Close", "关闭" },
      { "OK", "确定" },
      { "Yes", "是" },
      { "&Yes", "是(&Y)" },
      { "No", "否" },
      { "&No", "否(&N)" },
      { "Abort", "中止" },
      { "&Abort", "中止(&A)" },
      { "Retry", "重试" },
      { "&Retry", "重试(&R)" },
      { "Ignore", "忽略" },
      { "Apply", "应用" },
      { "Import CSV File", "导入CSV文件" },
      { "Load data from file", "从文件导入数据" },
      { "All Supported Files (%1)", "所有支持的文件（%1）" },
      { "Select one or more files to open", "选择一个或多个要打开的文件" },
      { "Recent data files", "最近导入的数据文件" },
      { "Fast Fourier Transform", "快速傅里叶变换" },
      { "DataLoad CSV", "CSV数据导入" },
      { "Delete Imported File", "删除导入文件" },
      { "Time column problem detected", "检测到时间列问题" },
      { "unknown", "未知" },
      { "The time column in CSV file [%1] is not monotonically increasing.\nPlotJuggler has automatically switched to using the row number as the X axis.\nProblematic line numbers: %2",
        "CSV文件 [%1] 的时间列不是单调递增的。\nPlotJuggler 已自动切换为使用数据行号作为X轴。\n异常行号：%2" },
      { "No imported file data is currently available.", "当前没有可删除的导入文件数据。" },
      { "Select imported file to remove:", "选择要删除的导入文件：" },
      { "Remove data loaded from this file?\n\n%1", "是否删除该文件导入的数据？\n\n%1" },
      { "This imported file doesn't have a removable data record yet.",
        "这个导入文件当前还没有可删除的数据记录。" },
      { "This file shares one or more series names with other imported files, so it can't be safely removed by file.\n\nPlease enable Add prefix when importing multiple files, then delete the corresponding file or group.",
        "这个文件与其他导入文件存在同名时间序列，因此暂时无法按文件安全删除。\n\n请在导入多个文件时启用“添加前缀”，然后删除对应的文件或分组。" },
      { " (Prefix: %1)", "（前缀：%1）" },
      { "  [Prefix: %1]", "  [前缀：%1]" },
      { "  [%1]", "  [%1]" },
      { "Default first column as X axis", "默认第一列数据为X轴" },
      { "When enabled, CSV import will use the first column as X axis if it is monotonically increasing; otherwise it will use the row number as X axis.",
        "启用后，导入CSV时会优先将第一列作为X轴；如果第一列不满足单调递增，则自动改用数据行号作为X轴。" },
      { "Select a single custom timeseries to edit it", "请选择一个自定义时间序列后再编辑" },
      { "Edit the selected custom timeseries", "编辑选中的自定义时间序列" },
      { "Delete the selected custom timeseries", "删除选中的自定义时间序列" },
      { "Select one or more custom timeseries to delete them", "请选择一个或多个自定义时间序列后再删除" },
      { "Create a new timeseries", "创建新的时间序列" },
      { "Search box to Custom Series", "自定义序列搜索框" },
      { "Remove all the time series or just the data point.", "删除全部时间序列或仅删除数据点。" },
      { "Values", "数值" },
      { "Custom Series:", "自定义序列：" },
      { "Filter...", "筛选..." },
      { "Delete Group", "删除分组" },
      { "Delete Group Data", "删除分组数据" },
      { "Delete group [%1] and all its data?", "是否删除分组 [%1] 及其全部数据？" },
      { "Split plot horizontally", "水平拆分图表" },
      { "Split plot vertically", "垂直拆分图表" },
      { "Create a custom timeseries", "创建自定义时间序列" },
      { "Rename...", "重命名..." },
      { "Remove", "删除" },
      { "Create New Timeseries", "创建新时间序列" },
      { "Modify Timeseries", "修改时间序列" },
      { "Open Snippet Library", "打开函数库" },
      { "Change the name of the function", "修改函数名称" },
      { "A function with the same name exists already in the list of saved functions.\n",
        "已存在同名函数，且该函数已保存在函数列表中。\n" },
      { "Overwrite", "覆盖" },
      { "Name of the Function", "函数名称" },
      { "Name:", "名称：" },
      { "Error", "错误" },
      { "Failed to open the file [%1]", "打开文件失败 [%1]" },
      { "Failed to create math plot: %1", "创建数学曲线失败：%1" },
      { "Everything is fine :)", "一切正常 :)" },
      { "Duplicate Column Name", "重复的列名" },
      { "Multiple columns have the same name.\nThe column number will be added as a suffix.",
        "存在多个相同的列名。\n系统会自动在名称后追加列号作为后缀。" },
      { "Loading the CSV file", "正在加载CSV文件" },
      { "Loading... please wait", "正在加载，请稍候" },
      { "Delete data:\n\n[Delete All]: remove timeseries and plots.\n[Delete Imported File]: remove the data loaded from one imported file.\n[Delete Points]: reset data points, but keep plots and timeseries.\n",
        "删除数据：\n\n[删除全部]：删除时间序列和图表。\n[删除导入文件]：删除某一个导入文件对应的数据。\n[删除数据点]：清空数据点，但保留图表和时间序列。\n" },
      { "CSV Loader", "CSV导入器" },
      { "Use row number as X axis", "使用行号作为X轴" },
      { "Select a column to be used as X axis", "选择一列作为X轴" },
      { "Combine Date + Time columns", "合并日期列和时间列" },
      { "Categorical variables defined in yaxisdef.xlsx can only be displayed alone in a single plot.",
        "yaxisdef.xlsx 中定义的离散/状态变量只能单独显示在一张图中，不能与其他变量同图绘制。" },
      { "Columns:", "列：" },
      { "Delimiter:", "分隔符：" },
      { "\",\" (comma)", "\",\"（逗号）" },
      { "\";\" (semicolon)", "\";\"（分号）" },
      { "\" \" (space)", "\" \"（空格）" },
      { "\"\\t\" (tab)", "\"\\t\"（制表符）" },
      { "Detect timestamp format automatically", "自动识别时间戳格式" },
      { "Custom Format", "自定义格式" },
      { "Date Format Help", "日期格式帮助" },
      { "Preview (first 100 lines at most):", "预览（最多显示前100行）：" },
      { "Table View", "表格视图" },
      { "Raw Text", "原始文本" },
      { "FFT Toolbox", "FFT工具箱" },
      { "Drag and Drop a timeseries here (from the left panel):", "将左侧的时间序列拖放到这里：" },
      { "Range of data to be processed:", "待处理数据范围：" },
      { "All Data", "全部数据" },
      { "Only data in zoomed area", "仅缩放区域内的数据" },
      { "Remove Average (DC, 0 Hz)", "移除平均值（直流分量，0 Hz）" },
      { "Calculate", "计算" },
      { "FFT: Frequencies", "FFT：频率谱" },
      { "Save Curve", "保存曲线" },
      { "Add suffix:", "添加后缀：" },
      { "Manual sampling interval", "手动设置采样时间间隔" },
      { "<html><head/><body><p><span style=\" font-weight:600;\">IMPORTANT</span>: FFT expects data to be sampled with a constant dT.</p><p>If that is not the case, the results will be inaccurate.</p><p>This plugin will not apply any resampling to your data.</p></body></html>",
        "<html><head/><body><p><span style=\" font-weight:600;\">重要</span>：FFT 要求数据以固定采样间隔 dT 采样。</p><p>如果不是这样，结果将不准确。</p><p>此插件不会自动对数据进行重采样。</p></body></html>" },
      { "Invalid sampling interval", "无效的采样时间间隔" },
      { "Sampling interval must be greater than zero.", "采样时间间隔必须大于零。" },
      { "Function editor", "函数编辑器" },
      { "Single Function", "单个函数" },
      { "Additional source timeseries:", "附加输入时间序列：" },
      { "Function library:", "函数库：" },
      { "Function Preview:", "函数预览：" },
      { "name the new timeseries", "输入新时间序列名称" },
      { "Add your global variables here", "在此填写全局变量" },
      { "Write your function here", "在此编写函数" },
      { "Batch Functions", "批量函数" },
      { "Input time series. Select them using the filter box.", "输入时间序列，请使用筛选框进行选择。" },
      { "Filter:", "筛选：" },
      { "Contains", "包含" },
      { "Wildcard", "通配符" },
      { "RegExp", "正则表达式" },
      { "Prefix", "前缀" },
      { "Suffix", "后缀" },
      { "prefix / suffix to add to the names", "添加到名称中的前缀 / 后缀" },
      { "Create New Time Series", "创建新的时间序列" },
      { "<html><head/><body><p>The timeseries that provides the (time,value) pairs to compute the function <span style=\" font-weight:600;\">calc(time,value)</span></p></body></html>",
        "<html><head/><body><p>提供 (time, value) 数据对，用于计算函数 <span style=\" font-weight:600;\">calc(time,value)</span> 的时间序列。</p></body></html>" },
      { "<html><head/><body><p>Input timeseries. Provides arguments <span style=\" font-weight:600;\">time </span>and<span style=\" font-weight:600;\"> value</span>: </p></body></html>",
        "<html><head/><body><p>输入时间序列，提供参数 <span style=\" font-weight:600;\">time</span> 和 <span style=\" font-weight:600;\">value</span>：</p></body></html>" },
      { "drag & drop here the input timeseries", "将输入时间序列拖放到这里" },
      { "<html><head/><body><p>Remove selected time series.</p></body></html>",
        "<html><head/><body><p>删除选中的时间序列。</p></body></html>" },
      { "<html><head/><body><p>Drag &amp; Drop your additional timeseries here.</p></body></html>",
        "<html><head/><body><p>将附加时间序列拖放到这里。</p></body></html>" },
      { "<html><head/><body><p>Import functions from a XML library.</p></body></html>",
        "<html><head/><body><p>从XML函数库导入函数。</p></body></html>" },
      { "<html><head/><body><p>Export functions from a XML library.</p></body></html>",
        "<html><head/><body><p>导出函数到XML函数库。</p></body></html>" },
      { "<html><head/><body><p>Save the current function in the library.</p></body></html>",
        "<html><head/><body><p>将当前函数保存到函数库中。</p></body></html>" },
      { "<html><head/><body><p>To load this function, <span style=\" font-weight:600;\">double-click</span> on it.</p></body></html>",
        "<html><head/><body><p>双击此项即可加载该函数。</p></body></html>" },
      { "<html><head/><body><p>Name of the new time series.</p></body></html>",
        "<html><head/><body><p>新时间序列的名称。</p></body></html>" },
      { "<html><head/><body><p>Global variables</p></body></html>",
        "<html><head/><body><p>全局变量</p></body></html>" },
      { "<html><head/><body><p>Portion of code outside the function.</p><p>Useful to add global variables.</p></body></html>",
        "<html><head/><body><p>函数外部的代码片段。</p><p>适合用于定义全局变量。</p></body></html>" },
      { "<html><head/><body><p>Write your function implementation here. </p><p>It <span style=\" font-weight:600;\">must</span> return a new value. </p><p>The time used in the new time series will be the same.</p></body></html>",
        "<html><head/><body><p>在这里编写函数实现。</p><p>它<span style=\" font-weight:600;\">必须</span>返回一个新值。</p><p>新时间序列将沿用原始时间轴。</p></body></html>" },
      { "<html><head/><body><p>Apply the Lua function below  to <span style=\" font-weight:600;\">all </span>the series on the left table.<br/>Specify the prefix/suffix to be added to the original name.</p></body></html>",
        "<html><head/><body><p>将下方 Lua 函数应用到左侧表格中的<span style=\" font-weight:600;\">所有</span>时间序列。<br/>请指定要添加到原始名称上的前缀或后缀。</p></body></html>" },
      { "<html><head/><body><p><span style=\" font-weight:600;\">Drag and Drop </span>a timeseries here, to assign a color to the background, using the ColorMap.</p><p>Click this button to change it.</p></body></html>",
        "<html><head/><body><p>将时间序列<span style=\" font-weight:600;\">拖放</span>到这里，可使用颜色映射为背景着色。</p><p>点击此按钮可修改背景映射。</p></body></html>" },
      { "<html><head/><body><p>Fullscreen</p></body></html>",
        "<html><head/><body><p>全屏显示</p></body></html>" },
      { "<html><head/><body><p>Close Plot Area</p></body></html>",
        "<html><head/><body><p>关闭绘图区</p></body></html>" },
      { "<html><head/><body><p>Load data from file</p></body></html>",
        "<html><head/><body><p>从文件导入数据</p></body></html>" },
      { "<html><head/><body><p><span style=\" font-weight:700;\">Quick Reload</span></p><p>Reload the last file, keeping exactly the same configuration.</p></body></html>",
        "<html><head/><body><p><span style=\" font-weight:700;\">快速重新加载</span></p><p>按原有配置重新加载上一次的文件。</p></body></html>" },
      { "<html><head/><body><p>Recent data files</p></body></html>",
        "<html><head/><body><p>最近导入的数据文件</p></body></html>" },
      { "<html><head/><body><p>Useful when comparing 2 or more files containing the same timeseries.<br/><br/>You will be asked to add a prefix to the name of the timeseries, and you will <span style=\" font-weight:704;\">not</span> remove previously loaded data.</p></body></html>",
        "<html><head/><body><p>当比较两个或多个包含相同时间序列的文件时非常有用。<br/><br/>系统会要求你为时间序列名称添加前缀，并且<span style=\" font-weight:704;\">不会</span>删除此前已加载的数据。</p></body></html>" },
      { "<html><head/><body><p>When loading a file, don't replace timeseries with the same name, but merge them instead.</p><p>If this is not checked, new data will replace the old one (default)</p></body></html>",
        "<html><head/><body><p>加载文件时，不替换同名时间序列，而是将其合并。</p><p>如果不勾选，新数据会替换旧数据（默认行为）。</p></body></html>" },
      { "<html><head/><body><p>When active, the zoom of all the plots is synchronized.</p></body></html>",
        "<html><head/><body><p>启用后，所有图表的缩放将保持同步。</p></body></html>" },
      { "<html><head/><body><p>Change the amount of information displayed with the vertical TimeTracker</p></body></html>",
        "<html><head/><body><p>切换垂直时间跟踪线显示的信息量。</p></body></html>" },
      { "<html><head/><body><p>Create a <span style=\" font-weight:700;\">reference point</span> (blue vertical line) where the vertical line (red line) is.</p><p>From now on, you will see the difference from the reference point.</p></body></html>",
        "<html><head/><body><p>在当前垂直线（红线）位置创建一个<span style=\" font-weight:700;\">参考点</span>（蓝色垂直线）。</p><p>之后将显示相对于参考点的差值。</p></body></html>" },
      { "<html><head/><body><p>Hide/Mode/show the Legend</p></body></html>",
        "<html><head/><body><p>隐藏 / 切换 / 显示图例</p></body></html>" },
      { "<html><head/><body><p>Show/Hide the grid</p></body></html>",
        "<html><head/><body><p>显示或隐藏网格</p></body></html>" },
      { "<html><head/><body><p>If checked, an offset will be applied to each timeseries to ensure that the first time instant is equal to zero.</p></body></html>",
        "<html><head/><body><p>勾选后，会为每条时间序列应用时间偏移，使其起始时刻为零。</p></body></html>" },
      { "<html><head/><body><p>If active, visualize the current time as DateTime ( YYYY/MM/DD:m::s::ms)</p></body></html>",
        "<html><head/><body><p>启用后，以日期时间格式显示当前时间（YYYY/MM/DD:m:s:ms）。</p></body></html>" },
      { "<html><head/><body><p>Zoom Out All</p></body></html>",
        "<html><head/><body><p>全部缩放还原</p></body></html>" },
      { "<html><head/><body><p>Loop</p></body></html>",
        "<html><head/><body><p>循环播放</p></body></html>" },
      { "<html><head/><body><p>Start/Stop player</p><p>( <span style=\" font-weight:600;\">Space </span>)</p></body></html>",
        "<html><head/><body><p>开始或停止播放</p><p>（<span style=\" font-weight:600;\">空格键</span>）</p></body></html>" },
      { "<html><head/><body><p>Rate (speed multiplier)</p></body></html>",
        "<html><head/><body><p>播放速率（速度倍率）</p></body></html>" },
      { "<html><head/><body><p>Step size to move the time tracker (use the LEFT/RIGHT arrows)</p></body></html>",
        "<html><head/><body><p>移动时间跟踪线的步长（使用左右方向键）。</p></body></html>" },
      { "File name:", "文件名：" },
      { "Files of type:", "文件类型：" },
      { "Look in:", "查找范围：" },
      { "All Files (*)", "所有文件 (*)" }
      ,{ "The time column in CSV file [%1] is not monotonically increasing.\nPlotJuggler has discarded the data before line %2 and imported only the monotonically increasing tail.\nProblematic line numbers: %3",
        "CSV文件 [%1] 的时间列不是单调递增的。\nPlotJuggler 已丢弃第 %2 行之前的数据，仅导入后续保持单调递增的数据。\n异常行号：%3" },
      { "Set Grid Layout...", "设置图窗网格..." },
      { "Set Grid Layout", "设置图窗网格" },
      { "Rows:", "行：" },
      { "Columns:", "列：" }
      ,{ "Legend Settings", QString::fromUtf8(u8"\u56fe\u4f8b\u8bbe\u7f6e") },
      { "Choose where the legend is shown and how curve names are displayed.",
        QString::fromUtf8(u8"\u8bbe\u7f6e\u56fe\u4f8b\u7684\u663e\u793a\u4f4d\u7f6e\u4ee5\u53ca\u66f2\u7ebf\u540d\u79f0\u7684\u663e\u793a\u65b9\u5f0f\u3002") },
      { "Show legend", QString::fromUtf8(u8"\u663e\u793a\u56fe\u4f8b") },
      { "Legend position", QString::fromUtf8(u8"\u56fe\u4f8b\u4f4d\u7f6e") },
      { "Legend text", QString::fromUtf8(u8"\u56fe\u4f8b\u6587\u5b57") },
      { "Bottom Right", QString::fromUtf8(u8"\u53f3\u4e0b\u89d2") },
      { "Bottom Left", QString::fromUtf8(u8"\u5de6\u4e0b\u89d2") },
      { "Full path", QString::fromUtf8(u8"\u5b8c\u6574\u540d\u79f0") },
      { "Brief name", QString::fromUtf8(u8"\u7b80\u7565\u540d\u79f0") },
      { "Top Left", QString::fromUtf8(u8"\u5de6\u4e0a\u89d2") },
      { "Top Right", QString::fromUtf8(u8"\u53f3\u4e0a\u89d2") },
      { "Outside Right", QString::fromUtf8(u8"\u56fe\u7a97\u5916\u53f3\u4fa7") },
      { "State Bars Settings", QString::fromUtf8(u8"\u72b6\u6001\u77e9\u5f62\u6761\u8bbe\u7f6e") },
      { "State Bars Settings...", QString::fromUtf8(u8"\u72b6\u6001\u77e9\u5f62\u6761\u8bbe\u7f6e...") },
      { "Top", QString::fromUtf8(u8"\u9876\u90e8") },
      { "Bottom", QString::fromUtf8(u8"\u5e95\u90e8") },
      { "Bars position", QString::fromUtf8(u8"\u77e9\u5f62\u6761\u4f4d\u7f6e") },
      { "Bars height", QString::fromUtf8(u8"\u77e9\u5f62\u6761\u9ad8\u5ea6") },
      { "Font size", QString::fromUtf8(u8"\u5b57\u4f53\u5927\u5c0f") },
      { "Lock X Axis Range", QString::fromUtf8(u8"\u56fa\u5b9aX\u8f74\u8303\u56f4") },
      { "Lock Y Axis Range", QString::fromUtf8(u8"\u56fa\u5b9aY\u8f74\u8303\u56f4") },
      { "Set X Axis Range", QString::fromUtf8(u8"\u8bbe\u7f6eX\u8f74\u8303\u56f4") },
      { "Set Y Axis Range", QString::fromUtf8(u8"\u8bbe\u7f6eY\u8f74\u8303\u56f4") },
      { "Minimum", QString::fromUtf8(u8"\u6700\u5c0f\u503c") },
      { "Maximum", QString::fromUtf8(u8"\u6700\u5927\u503c") },
      { "Keep equal axis scale", QString::fromUtf8(u8"\u5750\u6807\u8f74\u523b\u5ea6\u5bbd\u5ea6\u4fdd\u6301\u4e00\u81f4") },
      { "When enabled, X and Y use the same scale so XY trajectories are not distorted.",
        QString::fromUtf8(u8"\u52fe\u9009\u540e\uff0cX \u8f74\u548c Y \u8f74\u4f7f\u7528\u76f8\u540c\u523b\u5ea6\uff0c\u9632\u6b62 XY \u8f68\u8ff9\u56e0\u6bd4\u4f8b\u4e0d\u4e00\u81f4\u800c\u5931\u771f\u3002") },
      { "Add a new tab", QString::fromUtf8(u8"\u65b0\u5efaTab") },
      { "Delete all tabs", QString::fromUtf8(u8"\u5220\u9664\u6240\u6709Tab") }
    };
    return map;
  }
};

struct TranslatorState
{
  std::unique_ptr<BuiltinTranslator> translator = std::make_unique<BuiltinTranslator>();
  std::unique_ptr<QTranslator> qt_translator = std::make_unique<QTranslator>();
  std::unique_ptr<QTranslator> qtbase_translator = std::make_unique<QTranslator>();
  QString current_language = QString::fromLatin1(kLanguageEnglish);
};

TranslatorState& state()
{
  static TranslatorState instance;
  return instance;
}

QString storedLanguage()
{
  QSettings settings;
  return normalizeLanguage(settings.value(kUiLanguageKey, kLanguageEnglish).toString());
}

QStringList qtTranslationSearchPaths()
{
  QStringList paths;
  paths.push_back(QLibraryInfo::location(QLibraryInfo::TranslationsPath));

  const QString app_dir = QCoreApplication::applicationDirPath();
  paths.push_back(QDir(app_dir).filePath("translations"));
  paths.push_back(QDir(app_dir).filePath("../translations"));

  paths.removeDuplicates();
  return paths;
}

bool loadQtTranslation(QTranslator* translator, const QString& catalog, const QString& language)
{
  for (const QString& path : qtTranslationSearchPaths())
  {
    if (!path.isEmpty() && translator->load(QString("%1_%2").arg(catalog, language), path))
    {
      return true;
    }
  }
  return false;
}

}  // namespace

namespace PJ
{
namespace UiLanguageManager
{

QString currentLanguage()
{
  return state().current_language;
}

bool setLanguage(QApplication& app, const QString& language)
{
  const QString normalized = normalizeLanguage(language);
  auto& translator_state = state();

  app.removeTranslator(translator_state.translator.get());
  app.removeTranslator(translator_state.qt_translator.get());
  app.removeTranslator(translator_state.qtbase_translator.get());
  if (normalized == QString::fromLatin1(kLanguageChinese))
  {
    if (loadQtTranslation(translator_state.qt_translator.get(), "qt", normalized))
    {
      app.installTranslator(translator_state.qt_translator.get());
    }
    if (loadQtTranslation(translator_state.qtbase_translator.get(), "qtbase", normalized))
    {
      app.installTranslator(translator_state.qtbase_translator.get());
    }
    app.installTranslator(translator_state.translator.get());
  }

  translator_state.current_language = normalized;

  QSettings settings;
  settings.setValue(kUiLanguageKey, normalized);
  return true;
}

void initialize(QApplication& app)
{
  setLanguage(app, storedLanguage());
}

}  // namespace UiLanguageManager
}  // namespace PJ
