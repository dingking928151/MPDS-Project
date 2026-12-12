# MPDS Project walkthrough

Screen recording of the local app with synthetic English narration and Chinese subtitles. The highlighted pointer is used only in the recording.

## 00:00   A local ledger

How much can we spend on dinner without crossing the food budget? Let's check the December sample in M P D S.

这顿晚餐还能花多少？用 12 月的演示账本来算一算。

## 00:07   Monthly overview

Income minus expenses leaves four thousand seven hundred and ninety-eight yuan and fifty cents. The savings rate is fifty-four point eight percent.

收入减去支出后，结余为 4,798.50 元，储蓄率为 54.8%。

## 00:16   Compare spending

Switch from six months to individual days. The large spike is rent. Select Food in the spending chart to inspect just that category.

半年对比可切换成每日支出。点击餐饮分类，查看相关流水。

## 00:25   Filter and export

The three food purchases total seven hundred and thirty-eight yuan. Sort by amount and export exactly these three rows to a C S V file.

三笔餐饮支出合计 738 元。按金额排序，只导出这三条记录。

## 00:35   Budget headroom

The monthly food limit is nine hundred. We have already spent eighty-two percent. That leaves one hundred and sixty-two yuan for dinner.

餐饮预算 900 元，已用 82%，还剩 162 元。

## 00:44   Preview a purchase

Enter a dinner expense. At two hundred yuan the preview shows an overrun. Change it to one hundred and sixty-two and the remaining budget becomes zero.

先试填 200 元，界面提示超额。改成 162 元后，预算恰好用尽。

## 00:54   Check the threshold

Save the entry. The category now shows a hundred percent. The warning is visible even after the confirmation message disappears.

保存后达到 100%。即使提示消失，预算页仍会标记已达上限。

## 01:03   Correct a receipt

The final receipt was only one hundred and fifty. Edit the same transaction. Twelve yuan is now available, and the warning returns to amber.

实际账单是 150 元。编辑原流水后还剩 12 元，预警恢复为橙色。

## 01:12   Recover a deletion

Delete the dinner with confirmation. The total falls. Restore it from Recently Deleted and the account includes the expense again.

确认删除后合计下降。在回收站恢复这笔流水，系统重新统计。

## 01:21   Reuse a plan

Move to January and copy last month's budgets. The copy fills missing categories and preserves any limits already set.

切换到次年 1 月，复制上月预算。系统只补缺项，保留已有额度。

## 01:30   Recurring entries

Salary and rent post once per month on sign-in. We can pause a rule, or resume it without changing earlier entries.

工资和房租每月登录时自动入账一次。暂停或恢复规则不影响已有流水。

## 01:38   Check the report

Back in December, the revised balance is four thousand six hundred and forty-eight yuan and fifty cents. Compare the five largest expenses with the text report below.

回到 12 月，结余变为 4,648.50 元。对照前五大支出和下方文本报表。

## 01:48   Verify persistence

Sign in again. Dinner is still there. Rent and salary have not been duplicated, and the balance is unchanged.

再次登录，晚餐记录仍在，房租和工资没有重复入账，结余不变。

## 01:56   Two interfaces

Switch languages without changing the numbers. The graphical interface and console share the same C plus plus ledger and four local files.

切换语言不改变金额。图形界面与控制台共用同一套 C++ 逻辑和四张本地数据表。
