#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

//游戏1：电脑产生 0-9 的数，用户猜，大了/小了提示，直到猜对
void game1(){
    int answer = rand() % 10;
    int guess;

    printf("\n=== 猜数字（0-9）===\n");
    while(1){
        printf("请输入你猜的数字(0-9): ");
        scanf("%d", &guess);

        if (guess == answer){
            printf("猜对了！答案就是 %d。\n", answer);
            return;
        } else if(guess > answer){
            printf("大了。\n");
        } else{
            printf("小了。\n");
        }
    }
}

//游戏2：电脑生成三位互不重叠的十六进制数，用户最多猜 8 次
void game2(){
    const char hex[] = "0123456789ABCDEF";
    char answer[4];
    char input[64];
    int i,j,attempt;

    //生成三位互不重复的十六进制数
    for(i = 0; i < 3; i++){
        int dup;
        do{
            answer[i] = hex[rand() % 16];
            dup = 0;
            for(j = 0; j < i; j++){
                if(answer[j] == answer[i]){
                    dup = 1;
            	}
        	}
        }while(dup);
    }
    answer[3] = '\0';

    printf("\n=== 猜三位十六进制数（0-9、A-F，三位不重复，共 8 次机会）===\n");

    for (attempt = 1; attempt <= 8;) {
        int len = 0, valid = 1;
        int samePos = 0, sameNum = 0;
        int aUsed[3] = {0}, gUsed[3] = {0};

        printf("第 %d 次猜测，请输入三位十六进制数: ", attempt);
        scanf("%63s", input);

        //统一转大写并校验输入
        while (input[len]) {
            if (input[len] >= 'a' && input[len] <= 'f')
                input[len] = (char)(input[len] - 'a' + 'A');
            len++;
        }
        if (len != 3) valid = 0;
        for (i = 0; i < len && valid; i++)
            if (strchr(hex, input[i]) == NULL)
                valid = 0;
        if (!valid) {
            printf("输入不合法，请输入三位十六进制字符，本次不计入次数。\n");
            continue;
        }

        //统计：位置正确的个数、数字正确但位置不对的个数
        for(i = 0; i < 3; i++){
		
            if (input[i] == answer[i]) {
                samePos++;
                aUsed[i] = 1;
                gUsed[i] = 1;
            }
    	}
        for(i = 0; i < 3; i++){
            if (gUsed[i]) continue;
            for (j = 0; j < 3; j++){
                if (!aUsed[j] && input[i] == answer[j]) {
                    aUsed[j] = 1;
                    sameNum++;
                    break;
                }
        	}
        }

        //三个位全部猜对即获胜，按使用次数评分
        if(samePos == 3){
            int score = 100 - (attempt - 1) * 10;
            printf("猜对了！答案是 %s。\n", answer);
            printf("共用 %d 次猜中，得分 %d 分（首次猜中 100 分，每多用一次扣 10 分）。\n",
                   attempt, score);
            return;
        }

        printf("位置正确 %d 个，数字正确但位置不对 %d 个。\n", samePos, sameNum);
        attempt++;
    }

    printf("8 次机会用完，游戏失败。答案是 %s。\n", answer);
}

int main(void){
    int choice;

    srand((unsigned)time(NULL));

    printf("请选择游戏：1-猜数字0~9  2-猜三位十六进制数\n");
    scanf("%d", &choice);

    if(choice == 1){
        game1();
	}
    else if(choice == 2){
        game2();
	}
    else{
        printf("无效选择。\n");
	}
    return 0;
}