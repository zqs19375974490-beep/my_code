#include <stdio.h>

typedef struct {
    int targetDistance;
    int currentDistance;
    int commandCount;
    int maxCommands;
    int history[5];
} CruiseSystem;
/// @brief 
/// @param sys 
void runCar(CruiseSystem *sys);
void showHistory(CruiseSystem sys);

//////

int main(void)
{
    CruiseSystem mycar = {0};
    mycar.targetDistance = 100;
    mycar.maxCommands = 5;

    printf("=== 智能小车定点巡航系统启动 ===\n");
    printf("目标距离: %d, 最大指令数: %d\n\n",
           mycar.targetDistance, mycar.maxCommands);

    runCar(&mycar);
    showHistory(mycar);
    return 0;
}

void runCar(CruiseSystem *sys)
{
    int gear;
    int distanceMoved;

    while (sys->currentDistance < sys->targetDistance &&
           sys->commandCount < sys->maxCommands) {
        printf("当前进度: %d / %d。请输入速度挡位 (1-安全/2-普通/3-狂暴): ",
               sys->currentDistance, sys->targetDistance);

        if (scanf("%d", &gear) != 1) 
        {
            printf("输入无效，程序结束。\n");
            return;
        }
        if (gear < 1 || gear > 3)
         {
            printf("无效挡位，请输入 1、2 或 3。\n");
            continue;
        }

        sys->commandCount++;
        sys->history[sys->commandCount - 1] = gear;

        if (gear == 1) 
        {
            distanceMoved = 15;
        } else if (gear == 2) {
            distanceMoved = 25;
        } else {
            distanceMoved = 40 - sys->commandCount;
        }

        sys->currentDistance += distanceMoved;
        printf("本次行驶了 %d 个单位。\n", distanceMoved);

        if (sys->currentDistance >= sys->targetDistance) {
            printf("=== 巡航成功！顺利抵达终点，共耗费指令 %d 次。===\n",
                   sys->commandCount);
            return;
        }

        if (sys->commandCount == 2 && sys->currentDistance < 40) {
            printf("[警告]：进度落后，建议提升挡位！\n");
        }
        if (sys->commandCount == 3) {
            printf("[电机过热预警]：连续高负荷运行，巡航结束。\n");
            break;
        }
    }

    printf("=== 巡航失败！距离终点还差 %d 个单位。===\n",
           sys->targetDistance - sys->currentDistance);
}

void showHistory(CruiseSystem sys)
{
    printf("\n小车历史挡位记录为：");
    for (int i = 0; i < sys.commandCount; i++) {
        printf("%d ", sys.history[i]);
    }
    printf("\n");
}
