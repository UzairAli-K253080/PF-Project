#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <pthread.h>
#include <unistd.h>

#define TIME_LIMIT 60  // total time in seconds

// global game state
int time_left = TIME_LIMIT;
int game_over = 0;
pthread_mutex_t lock;

// Function prototypes
int login(char *id);
void saveScore(char *id, int score, int level, const char *feedback);
void *timer_func(void *arg);
const char* appreciation(int score, int level);

// Login function
int login(char *id) {
    char password[20];
    printf("Enter ID: ");
    scanf("%s", id);
    printf("Enter Password: ");
    scanf("%s", password);

    // For demo: fixed password = "1234"
    if(strcmp(password, "1234") == 0) {
        return 1; // success
    }
    return 0; // fail
}

// Save score + appreciation to file
void saveScore(char *id, int score, int level, const char *feedback) {
    FILE *fp = fopen("scores.txt", "a");
    if(fp == NULL) {
        printf("Error opening file!\n");
        return;
    }
    fprintf(fp, "%s Level:%d Score:%d Feedback:%s\n", id, level, score, feedback);
    fclose(fp);
}

// Timer thread function
void *timer_func(void *arg) {
    while (time_left > 0) {
        sleep(1);
        pthread_mutex_lock(&lock);
        time_left--;
        if (time_left <= 0) {
            game_over = 1;
        }
        pthread_mutex_unlock(&lock);
    }
    return NULL;
}

// Appreciation messages by level
const char* appreciation(int score, int level) {
    if(level == 1) { // Easy
        if(score >= 100) return "Wow! Excellent IQ on Easy level!";
        else if(score >= 60) return "Good job! But you can do even better on Easy level.";
        else return "Needs improvement. Practice more basic problems!";
    }
    else if(level == 2) { // Medium
        if(score >= 80) return "Great work! You have solid problem-solving skills.";
        else if(score >= 50) return "Nice effort! Keep practicing Medium problems.";
        else return "Needs improvement. Medium level requires more focus.";
    }
    else { // Hard
        if(score >= 60) return "Impressive! You tackled Hard level questions well.";
        else if(score >= 30) return "Not bad! Hard problems are challenging, keep practicing.";
        else return "Needs improvement, but don’t worry — Hard level is tough!";
    }
}

int main() {
    char id[20];
    int loggedIn = 0;
    int choice, a, b, ans, userAns, op;
    int score = 0;
    int streak = 0;
    int qCount = 0; // count how many questions answered

    srand(time(0));
    pthread_t timerThread;
    pthread_mutex_init(&lock, NULL);

    printf("Welcome to Math Quiz Game!\n");
    printf("1. Login\n2. Play as Guest\nChoice: ");
    scanf("%d", &choice);

    if(choice == 1) {
        loggedIn = login(id);
        if(!loggedIn) {
            printf("Login failed. Playing as Guest.\n");
            strcpy(id, "Guest");
        }
    } else {
        strcpy(id, "Guest");
    }

    printf("\nChoose Level:\n1. Easy\n2. Medium\n3. Hard\nChoice: ");
    scanf("%d", &choice);

    printf("\n--- Game Start! ---\n");
    printf("You have %d seconds total.\n", TIME_LIMIT);

    // start timer thread
    pthread_create(&timerThread, NULL, timer_func, NULL);

    // keep asking questions until time runs out
    while(1) {
        pthread_mutex_lock(&lock);
        if (game_over) {
            pthread_mutex_unlock(&lock);
            break; // time up
        }
        pthread_mutex_unlock(&lock);

        // generate numbers based on level
        if(choice == 1) { // Easy
            a = rand() % 10 + 1;
            b = rand() % 10 + 1;
        } else if(choice == 2) { // Medium
            a = rand() % 50 + 1;
            b = rand() % 20 + 1;
        } else { // Hard
            a = rand() % 100 + 1;
            b = rand() % 50 + 1;
        }

        // randomly pick operation: 0:+, 1:-, 2:*, 3:/
        op = rand() % 4;

        if(op == 0) {
            ans = a + b;
            printf("Q%d: %d + %d = ? ", qCount+1, a, b);
        }
        else if(op == 1) {
            ans = a - b;
            printf("Q%d: %d - %d = ? ", qCount+1, a, b);
        }
        else if(op == 2) {
            ans = a * b;
            printf("Q%d: %d * %d = ? ", qCount+1, a, b);
        }
        else {
            if(b == 0) b = 1; // avoid /0
            ans = a / b;
            printf("Q%d: %d / %d = ? (integer) ", qCount+1, a, b);
        }

        scanf("%d", &userAns);
        qCount++;

        if(userAns == ans) {
            printf("Correct!\n");
            score += 10;
            streak++;
            if(streak == 3) {
                printf("Streak Bonus! +5 points\n");
                score += 5;
                streak = 0;
            }
        } else {
            printf("Wrong! Answer was %d\n", ans);
            streak = 0;
        }

        pthread_mutex_lock(&lock);
        printf("Time left: %d seconds\n", time_left);
        pthread_mutex_unlock(&lock);
    }

    pthread_join(timerThread, NULL);

    printf("\n--- GAME OVER ---\n");
    printf("You answered %d questions.\n", qCount);
    printf("Final Score: %d\n", score);

    // appreciation feedback
    const char *feedback = appreciation(score, choice);
    printf("\n--- Performance Feedback ---\n%s\n", feedback);

    if(loggedIn) {
        saveScore(id, score, choice, feedback);
        printf("Score saved for user %s!\n", id);
    } else {
        printf("Guest mode - Score not saved.\n");
    }

    pthread_mutex_destroy(&lock);
    return 0;
}