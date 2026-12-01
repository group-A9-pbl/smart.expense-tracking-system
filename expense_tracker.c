#include <stdio.h>
#include <string.h>
#include <ctype.h>

#define MAX_CATS 5

struct Expense {
    char shop[60];
    float amt;
    int cat; // 0=Food, 1=Travel, 2=Shopping, 3=Bills, 4=Other
};

void lowerStr(char s[]) {
    for (int i = 0; s[i]; i++) {
        s[i] = tolower((unsigned char)s[i]);
    }
}

int getCategory(char text[]) {
    char temp[300];
    strcpy(temp, text);
    lowerStr(temp);

    if (strstr(temp, "canteen") || strstr(temp, "mess") || strstr(temp, "swiggy") || strstr(temp, "zomato") || strstr(temp, "food"))
        return 0;
    if (strstr(temp, "metro") || strstr(temp, "bus") || strstr(temp, "auto") || strstr(temp, "uber") || strstr(temp, "ola"))
        return 1;
    if (strstr(temp, "amazon") || strstr(temp, "flipkart") || strstr(temp, "mall") || strstr(temp, "shop"))
        return 2;
    if (strstr(temp, "jio") || strstr(temp, "airtel") || strstr(temp, "bill") || strstr(temp, "recharge"))
        return 3;
    return 4;
}

int parseSms(char sms[], struct Expense *exp) {
    char lower[300];
    strcpy(lower, sms);
    lowerStr(lower);

    // ignore credit or refund messages
    if (strstr(lower, "credited") != NULL) return 0;
    if (strstr(lower, "debited") == NULL && strstr(lower, "paid") == NULL && strstr(lower, "spent") == NULL)
        return 0;

    // find amount after rs or inr
    char *p = strstr(lower, "inr");
    if (p != NULL) {
        p += 3;
    } else {
        p = strstr(lower, "rs");
        if (p == NULL) return 0;
        p += 2;
        if (*p == '.') p++;
    }

    char num[30];
    int k = 0;
    while (*p && k < 29) {
        if (isdigit((unsigned char)*p) || *p == '.') {
            num[k++] = *p;
        } else if (*p != ',' && k > 0) {
            break;
        }
        p++;
    }
    num[k] = '\0';

    if (k == 0) return 0;
    exp->amt = (float)atof(num);

    // get shop or receiver name after "to " or "at "
    strcpy(exp->shop, "UPI / Bank");
    char *toPtr = strstr(lower, " to ");
    int shift = 4;
    if (toPtr == NULL) {
        toPtr = strstr(lower, " at ");
    }

    if (toPtr != NULL) {
        char *src = sms + (toPtr - lower) + shift;
        while (*src == ' ') src++;

        int j = 0;
        while (*src && j < 59 && *src != '.' && strncmp(src, " Ref", 4) != 0 && strncmp(src, " Avl", 4) != 0) {
            exp->shop[j++] = *src;
            src++;
        }
        exp->shop[j] = '\0';
    }

    char combo[400];
    snprintf(combo, sizeof(combo), "%s %s", exp->shop, sms);
    exp->cat = getCategory(combo);

    return 1;
}

int main() {
    char *catNames[MAX_CATS] = {"Food", "Travel", "Shopping", "Bills", "Other"};
    float budget[MAX_CATS] = {3000, 1500, 2000, 1500, 1000};
    float spent[MAX_CATS] = {0};

    char *msgs[] = {
        "INR 180.00 debited from A/c XX4321 on 28-11-26 to Campus Canteen UPI. Avl Bal: INR 4,820.00",
        "Rs. 1,850 debited via UPI to Amazon Pay on 29-11-26. Ref 633109841234.",
        "INR 299.00 spent on Jio Recharge at MyJio on 30-11-26."
    };

    int n = sizeof(msgs) / sizeof(msgs[0]);
    for (int i = 0; i < n; i++) {
        struct Expense e;
        if (parseSms(msgs[i], &e)) {
            spent[e.cat] += e.amt;
            printf("Added: %s | Rs %.2f | %s\n", e.shop, e.amt, catNames[e.cat]);

            if (spent[e.cat] >= 0.90 * budget[e.cat]) {
                int pct = (int)((spent[e.cat] / budget[e.cat]) * 100);
                printf("Alert: %d%% of %s budget used (Rs %.0f / Rs %.0f)\n",
                       pct, catNames[e.cat], spent[e.cat], budget[e.cat]);
            }
        }
    }

    return 0;
}
