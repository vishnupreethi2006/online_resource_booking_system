/*
 * ============================================================
 *  ONLINE BOOKING SYSTEM FOR SHARED RESOURCES
 *  Deadlock Avoidance using Banker's Algorithm
 *  
 *  Resources: Conference Rooms, Projectors, Workspaces
 *  Author: Resource Booking Simulator
 * ============================================================
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>

#define MAX_USERS     10
#define MAX_RESOURCES  3
#define MAX_NAME_LEN  32

/* ── Resource type names ── */
const char *resource_names[MAX_RESOURCES] = {
    "Conference Rooms",
    "Projectors",
    "Workspaces"
};

/* ── System state ── */
int num_users     = 0;
int num_resources = MAX_RESOURCES;

int available[MAX_RESOURCES];
int maximum[MAX_USERS][MAX_RESOURCES];
int allocation[MAX_USERS][MAX_RESOURCES];
int need[MAX_USERS][MAX_RESOURCES];

char user_names[MAX_USERS][MAX_NAME_LEN];

/* ============================================================
 *  Compute Need matrix:  need[i][j] = maximum[i][j] - allocation[i][j]
 * ============================================================ */
void compute_need(void) {
    for (int i = 0; i < num_users; i++)
        for (int j = 0; j < num_resources; j++)
            need[i][j] = maximum[i][j] - allocation[i][j];
}

/* ============================================================
 *  Safety Algorithm
 *  Returns true  → system is in a SAFE state
 *          false → system is UNSAFE (deadlock risk)
 *  safe_seq[] is filled with the safe execution sequence.
 * ============================================================ */
bool safety_algorithm(int safe_seq[], int *seq_len) {
    int work[MAX_RESOURCES];
    bool finish[MAX_USERS];

    /* Initialise */
    for (int j = 0; j < num_resources; j++)
        work[j] = available[j];
    for (int i = 0; i < num_users; i++)
        finish[i] = false;

    *seq_len = 0;

    /* Iterate until no more processes can be added */
    bool found;
    do {
        found = false;
        for (int i = 0; i < num_users; i++) {
            if (finish[i]) continue;

            /* Check if need[i] <= work */
            bool can_finish = true;
            for (int j = 0; j < num_resources; j++) {
                if (need[i][j] > work[j]) { can_finish = false; break; }
            }

            if (can_finish) {
                /* "Execute" process i – release its resources */
                for (int j = 0; j < num_resources; j++)
                    work[j] += allocation[i][j];
                finish[i] = true;
                safe_seq[(*seq_len)++] = i;
                found = true;
            }
        }
    } while (found);

    /* Safe iff all processes finished */
    for (int i = 0; i < num_users; i++)
        if (!finish[i]) return false;
    return true;
}

/* ============================================================
 *  Resource-Request Algorithm  (Banker's Algorithm main step)
 *  user_id  : index of requesting user
 *  request  : array of requested amounts per resource
 * ============================================================ */
typedef enum { GRANTED, DENIED_EXCEEDS_NEED, DENIED_EXCEEDS_AVAILABLE,
               DENIED_UNSAFE } RequestResult;

RequestResult resource_request(int user_id, int request[]) {
    /* Step 1 – request must not exceed declared need */
    for (int j = 0; j < num_resources; j++) {
        if (request[j] > need[user_id][j])
            return DENIED_EXCEEDS_NEED;
    }

    /* Step 2 – request must not exceed currently available */
    for (int j = 0; j < num_resources; j++) {
        if (request[j] > available[j])
            return DENIED_EXCEEDS_AVAILABLE;
    }

    /* Step 3 – pretend to grant and run safety check */
    for (int j = 0; j < num_resources; j++) {
        available[j]           -= request[j];
        allocation[user_id][j] += request[j];
        need[user_id][j]       -= request[j];
    }

    int safe_seq[MAX_USERS];
    int seq_len = 0;
    bool safe = safety_algorithm(safe_seq, &seq_len);

    if (safe) return GRANTED;

    /* Roll back – state is unsafe */
    for (int j = 0; j < num_resources; j++) {
        available[j]           += request[j];
        allocation[user_id][j] -= request[j];
        need[user_id][j]       += request[j];
    }
    return DENIED_UNSAFE;
}

/* ============================================================
 *  Release Resources
 * ============================================================ */
void release_resources(int user_id, int release[]) {
    for (int j = 0; j < num_resources; j++) {
        if (release[j] > allocation[user_id][j]) return;
    }
    for (int j = 0; j < num_resources; j++) {
        allocation[user_id][j] -= release[j];
        available[j]           += release[j];
        need[user_id][j]       += release[j];
    }
}

/* ============================================================
 *  Main - Dynamic JSON interface
 * ============================================================ */
int main(void) {
    int action_type;
    // 1 = request, 2 = safety check, 3 = release
    if (scanf("%d", &action_type) != 1) return 1;
    if (scanf("%d %d", &num_users, &num_resources) != 2) return 1;

    for (int j = 0; j < num_resources; j++) {
        scanf("%d", &available[j]);
    }

    for (int i = 0; i < num_users; i++) {
        scanf("%s", user_names[i]);
        for (int j = 0; j < num_resources; j++) scanf("%d", &allocation[i][j]);
        for (int j = 0; j < num_resources; j++) scanf("%d", &maximum[i][j]);
    }

    compute_need();

    int req_user_id = -1;
    int req_arr[MAX_RESOURCES];
    if (action_type == 1 || action_type == 3) {
        scanf("%d", &req_user_id);
        for(int j = 0; j < num_resources; j++) scanf("%d", &req_arr[j]);
    }

    int safe_seq[MAX_USERS];
    int seq_len = 0;
    bool is_safe = false;
    char status_str[64] = "SAFE";

    if (action_type == 2) {
        is_safe = safety_algorithm(safe_seq, &seq_len);
        if (!is_safe) strcpy(status_str, "UNSAFE");
    } else if (action_type == 1) {
        RequestResult r = resource_request(req_user_id, req_arr);
        if (r == GRANTED) {
            strcpy(status_str, "SAFE");
            safety_algorithm(safe_seq, &seq_len);
        } else if (r == DENIED_EXCEEDS_NEED) {
            strcpy(status_str, "DENIED_EXCEEDS_NEED");
        } else if (r == DENIED_EXCEEDS_AVAILABLE) {
            strcpy(status_str, "DENIED_EXCEEDS_AVAILABLE");
        } else if (r == DENIED_UNSAFE) {
            strcpy(status_str, "DENIED_UNSAFE");
        }
    } else if (action_type == 3) {
        release_resources(req_user_id, req_arr);
        is_safe = safety_algorithm(safe_seq, &seq_len);
        if (!is_safe) strcpy(status_str, "UNSAFE");
    }

    // Output JSON
    printf("{\n");
    printf("  \"status\": \"%s\",\n", status_str);
    
    printf("  \"sequence\": [");
    if (strcmp(status_str, "SAFE") == 0) {
        for (int k = 0; k < seq_len; k++) {
            printf("\"%s\"", user_names[safe_seq[k]]);
            if (k < seq_len - 1) printf(", ");
        }
    }
    printf("],\n");

    printf("  \"available\": [");
    for (int j = 0; j < num_resources; j++) {
        printf("%d", available[j]);
        if (j < num_resources - 1) printf(", ");
    }
    printf("]\n");
    printf("}\n");

    return 0;
}
