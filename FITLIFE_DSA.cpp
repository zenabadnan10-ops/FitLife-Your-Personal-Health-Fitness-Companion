#include <iostream>
#include <fstream>
#include <string>
#include <ctime>
#include <vector>
using namespace std;


const int STYLE_NORMAL = 0, STYLE_GOOD = 1, STYLE_WARN = 2, STYLE_TITLE = 3, STYLE_ACCENT = 4;
void showLine(const string& text, int style);


void uiHeader(const string& title);
void uiSection(const string& title);
void uiSuccess(const string& message);
void uiError(const string& message);
void uiWarning(const string& message);
void uiInfo(const string& message);
void uiCard(const string& title, const vector<string>& rows, int style = STYLE_TITLE);
int  uiMenu(const string& title, const vector<string>& items);
int  uiSelect(const vector<string>& items, const string& zero,
              const string& title = "MENU", bool showLogs = true);
string uiReadLine(const string& prompt);
string uiReadText(const string& prompt, int maxLen = 60);
int  uiReadInt(const string& prompt, int lo, int hi);
void uiPause();


string padText(string s, int width) {
    if ((int)s.size() > width) s = s.substr(0, width - 2) + "..";
    while ((int)s.size() < width) s += ' ';
    return s;
}

const int MAX_USERS = 100, MAX_EXERCISES = 100, MAX_ITEMS = 100, MAX_CHOICES = 7;
const string DATA_FOLDER = "data/";

int textToInt(string s) {
    int num = 0;
    int sign = 1;
    int i = 0;
    if (s.length() > 0 && s[0] == '-') {
        sign = -1;
        i = 1;
    }
    while (i < (int)s.length()) {
        if (s[i] >= '0' && s[i] <= '9') {
            num = num * 10 + (s[i] - '0');
        }
        i++;
    }
    return num * sign;
}


double textToDouble(string s) {
    double num = 0;
    double place = 0.1;
    int afterDot = 0;
    int i = 0;
    while (i < (int)s.length()) {
        if (s[i] == '.') {
            afterDot = 1;
        } else if (s[i] >= '0' && s[i] <= '9') {
            int digit = s[i] - '0';
            if (afterDot == 0) {
                num = num * 10 + digit;
            } else {
                num = num + digit * place;
                place = place * 0.1;
            }
        }
        i++;
    }
    return num;
}

struct Exercise {
    int id, difficulty, equipment, minutes, caution;
    string name, muscle, category, description;
};

struct WorkoutRecord {
    int id, userId, minutes, calories, done, total;
    string date, name, status;
};

struct TreeNode {
    int id;
    string name;
    TreeNode* firstChild;
    TreeNode* nextSibling;
};

int uiAskChoice(const string& heading, int step, int total, const string& question, const vector<string>& options);


// ---------------- MEMBER 1: STACK, DECISION TREE, PROFILE DATA ----------------
string goals[5] = {
    "Weight Loss", "Muscle Gain", "General Fitness", "Strength Improvement", "Maintaining Fitness"
};
string levels[3] = {
    "Beginner", "Intermediate", "Advanced"
};
string places[2] = {
    "Home", "Gym"
};
string equipmentNames[4] = {
    "No Equipment", "Dumbbells", "Resistance Bands", "Full Gym"
};
string dayNames[5] = {
    "2 Days", "3 Days", "4 Days", "5 Days", "6 Days"
};
string durationNames[4] = {
    "15-20 Minutes", "30 Minutes", "45 Minutes", "60 Minutes"
};
string styles[4] = {
    "Full Body", "Upper/Lower", "Push/Pull/Legs", "Cardio + Strength"
};
string limits[5] = {
    "None", "Avoid jumping / high impact", "Avoid overhead movements", "Avoid lower-back loading", "Avoid heavy weights"
};

struct Recommendation {
    string code, title, details, focus, reps;
    string place, equipment, schedule, safety;
    int sets, days, exerciseTarget;
    int choice[MAX_CHOICES];
    int limitation;
};

struct UserProfile {
    int id, age, choice[MAX_CHOICES], limitation;
    string name, preferences, plan;
    double height, weight;
};

struct StackNode {
    Recommendation data;
    StackNode* next;
};

StackNode* recommendationTop = NULL;
int stackOwnerId = 0;

UserProfile users[MAX_USERS];
int userCount = 0;
int nextUserId = 1;
UserProfile currentUser;
int loggedIn = 0;

void clearRecommendationStack() {
    while (recommendationTop != NULL) {
        StackNode* temp = recommendationTop;
        recommendationTop = temp->next;
        delete temp;
    }
}

void checkStackOwner() {
    if (stackOwnerId != currentUser.id) {
        clearRecommendationStack();
        stackOwnerId = currentUser.id;
    }
}

void pushRecommendation(Recommendation rec) {
    checkStackOwner();
    StackNode* newNode = new StackNode;
    newNode->data = rec;
    newNode->next = recommendationTop;
    recommendationTop = newNode;
}

int popRecommendation(Recommendation &rec) {
    checkStackOwner();
    if (recommendationTop == NULL) return 0;
    StackNode* temp = recommendationTop;
    rec = temp->data;
    recommendationTop = temp->next;
    delete temp;
    return 1;
}

int peekRecommendation(Recommendation &rec) {
    checkStackOwner();
    if (recommendationTop == NULL) return 0;
    rec = recommendationTop->data;
    return 1;
}

void displayRecommendationStack() {
    checkStackOwner();
    if (recommendationTop == NULL) showLine("Stack is empty.", STYLE_WARN);
    int n = 0;
    for (StackNode* curr = recommendationTop; curr != NULL; curr = curr->next) {
        showLine(string(n++ == 0 ? "TOP -> " : "       ") + "| " + curr->data.title + " (" +
                 levels[curr->data.choice[1]] + ", " + dayNames[curr->data.choice[4]] + ", " +
                 durationNames[curr->data.choice[5]] + ")", STYLE_NORMAL);
    }
}

void saveUsers() {
    ofstream outFile(DATA_FOLDER + "users.txt");
    for (int i = 0; i < userCount; i++) {
        UserProfile u = users[i];
        outFile << u.id << '|' << u.name << '|' << u.age << '|' << u.height << '|' << u.weight
                << '|' << u.preferences << '|' << u.plan;
        for (int j = 0; j < MAX_CHOICES; j++) outFile << '|' << u.choice[j];
        outFile << '|' << u.limitation << '\n';
    }
}

void loadUsers() {
    ifstream inFile(DATA_FOLDER + "users.txt");
    if (!inFile) return;
    const int optionCount[MAX_CHOICES] = {5, 3, 2, 4, 5, 4, 4};
    string lineText;
    while (getline(inFile, lineText) && userCount < MAX_USERS) {
        UserProfile u;
        size_t pos = 0;
        string parts[15];
        int partCount = 0;
        while ((pos = lineText.find('|')) != string::npos && partCount < 14) {
            parts[partCount++] = lineText.substr(0, pos);
            lineText.erase(0, pos + 1);
        }
        parts[partCount++] = lineText;
        if (partCount < 15) continue;
        u.id = textToInt(parts[0]);
        u.name = parts[1];
        u.age = textToInt(parts[2]);
        u.height = textToDouble(parts[3]);
        u.weight = textToDouble(parts[4]);
        u.preferences = parts[5];
        u.plan = parts[6];
        for (int j = 0; j < MAX_CHOICES; j++) {
            u.choice[j] = textToInt(parts[7 + j]);
            if (u.choice[j] < 0 || u.choice[j] >= optionCount[j]) u.choice[j] = 0;
        }
        u.limitation = textToInt(parts[14]);
        if (u.limitation < 0 || u.limitation >= 5) u.limitation = 0;
        users[userCount++] = u;
        if (u.id >= nextUserId) nextUserId = u.id + 1;
    }
}

int findUser(int id) {
    for (int i = 0; i < userCount; i++) {
        if (users[i].id == id) return i;
    }
    return -1;
}

void storeCurrentUser() {
    int idx = findUser(currentUser.id);
    if (idx >= 0) users[idx] = currentUser;
    saveUsers();
}

void deleteAccount() {
    int idx = findUser(currentUser.id);
    if (idx >= 0) {
        for (int i = idx; i < userCount - 1; i++) users[i] = users[i + 1];
        userCount--;
        saveUsers();
    }
    loggedIn = 0;
}

bool askProfileQuestions(UserProfile &u, const string& heading) {
    UserProfile answers = u;
    const string questions[MAX_CHOICES] = {"Fitness goal", "Experience", "Environment", "Equipment",
                                           "Workout days", "Duration", "Workout style"};
    const string* options[MAX_CHOICES] = {goals, levels, places, equipmentNames, dayNames, durationNames, styles};
    const int count[MAX_CHOICES] = {5, 3, 2, 4, 5, 4, 4};
    for (int q = 0; q < MAX_CHOICES; q++) {
        int n = count[q];
        if (q == 3 && answers.choice[2] == 0) n = 3;
        int answer = uiAskChoice(heading, q + 1, 8, questions[q], vector<string>(options[q], options[q] + n));
        if (answer == 0) return false;
        answers.choice[q] = answer - 1;
    }
    int limitationAnswer = uiAskChoice(heading, 8, 8, "Physical limitation", vector<string>(limits, limits + 5));
    if (limitationAnswer == 0) return false;
    answers.limitation = limitationAnswer - 1;
    u = answers;
    return true;
}

const int LIMIT_FIELD = 7, AGE_FIELD = 8, TREE_COUNT = 9;

struct DecisionNode {
    string question;
    int field, low, high;
    int tree, value;
    DecisionNode* yes;
    DecisionNode* no;
};

DecisionNode* decisionRoot[TREE_COUNT] = {NULL};

DecisionNode* newLeaf(int tree, int value, string label) {
    return new DecisionNode{label, 0, 0, 0, tree, value, NULL, NULL};
}

DecisionNode* newQuestion(string q, int field, int low, int high, DecisionNode* y, DecisionNode* n) {
    return new DecisionNode{q, field, low, high, 0, 0, y, n};
}

DecisionNode* optionTree(int field, const string names[], int n, int from = 0) {
    if (from == n - 1) return newLeaf(field, from, names[from]);
    return newQuestion("Is it \"" + names[from] + "\"?", field, from, from,
                       newLeaf(field, from, names[from]), optionTree(field, names, n, from + 1));
}

void buildDecisionTree() {
    const string* names[8] = {goals, levels, places, equipmentNames, dayNames, durationNames, styles, limits};
    const int count[8] = {5, 3, 2, 4, 5, 4, 4, 5};
    for (int f = 0; f < 8; f++) decisionRoot[f] = optionTree(f, names[f], count[f]);
    decisionRoot[AGE_FIELD] = newQuestion("Is age under 16?", AGE_FIELD, 0, 15,
        newLeaf(AGE_FIELD, 1, "Young: lighter, supervised training"),
        newQuestion("Is age 60 or above?", AGE_FIELD, 60, 200,
            newLeaf(AGE_FIELD, 2, "Senior: add balance and longer warm-up"),
            newLeaf(AGE_FIELD, 0, "Adult: no age changes")));
}

int answerOf(const UserProfile& u, int field) {
    if (field == AGE_FIELD) return u.age;
    if (field == LIMIT_FIELD) return u.limitation;
    return u.choice[field];
}

DecisionNode* decide(DecisionNode* node, const UserProfile& u) {
    while (node->yes != NULL) {
        int a = answerOf(u, node->field);
        node = (a >= node->low && a <= node->high) ? node->yes : node->no;
    }
    return node;
}

void showDecisionTree(DecisionNode* node, string pad) {
    if (node == NULL) return;
    if (node->yes == NULL) {
        showLine(pad + "-> " + node->question, STYLE_GOOD);
        return;
    }
    showLine(pad + node->question, STYLE_NORMAL);
    showDecisionTree(node->yes, pad + "  YES ");
    showDecisionTree(node->no, pad + "  NO  ");
}

void showAllDecisionTrees() {
    const string titles[TREE_COUNT] = {"Goal", "Experience", "Environment", "Equipment", "Workout days",
                                       "Duration", "Style", "Limitation", "Age"};
    for (int i = 0; i < TREE_COUNT; i++) {
        uiSection("Tree " + to_string(i + 1) + ": " + titles[i]);
        showDecisionTree(decisionRoot[i], "");
    }
}

void deleteDecisionTree(DecisionNode* node) {
    if (node == NULL) return;
    deleteDecisionTree(node->yes);
    deleteDecisionTree(node->no);
    delete node;
}

void deleteDecisionTree(DecisionNode* roots[]) {
    for (int i = 0; i < TREE_COUNT; i++) {
        deleteDecisionTree(roots[i]);
        roots[i] = NULL;
    }
}

void applyLeaf(const DecisionNode* leaf, Recommendation& r) {
    int v = leaf->value;
    switch (leaf->tree) {
    case 0: {
        const string code[5] = {"WL", "MG", "GF", "ST", "MF"};
        const string title[5] = {"Weight Loss Plan", "Muscle Building Plan", "General Fitness Plan",
                                 "Strength Plan", "Fitness Maintenance Plan"};
        const string details[5] = {"Cardio with strength training", "Progressive strength exercises",
                                   "Balanced cardio and strength", "Controlled compound movements",
                                   "Balanced weekly routine"};
        const string reps[5] = {"12-15 reps", "8-12 reps", "10-12 reps", "6-10 reps", "10-12 reps"};
        r.code = code[v]; r.title = title[v]; r.details = details[v]; r.reps = reps[v];
        r.sets = (v == 1 || v == 3) ? 4 : 3;
        break;
    }
    case 1:
        if (v == 0) r.sets = 2;
        if (v == 2) r.sets++;
        break;
    case 2: r.place = places[v]; break;
    case 3: r.equipment = equipmentNames[v]; break;
    case 4: r.days = v + 2; break;
    case 5: {
        const int exercises[4] = {3, 5, 6, 8};
        r.exerciseTarget = exercises[v];
        if (v == 0 && r.sets > 3) r.sets = 3;
        break;
    }
    case 6: {
        const string split[4][3] = {{"Full Body"}, {"Upper", "Lower"}, {"Push", "Pull", "Legs"}, {"Cardio", "Strength"}};
        const int parts[4] = {1, 2, 3, 2};
        r.focus = styles[v];
        r.schedule = "";
        for (int d = 0; d < r.days; d++)
            r.schedule += (d ? ", " : "") + ("Day " + to_string(d + 1) + " " + split[v][d % parts[v]]);
        break;
    }
    case 7:
        if (v == 1) r.safety = "Low impact only: walk or cycle, no jumping";
        if (v == 2) r.safety = "No overhead presses or raises";
        if (v == 3) r.safety = "No deadlifts or bent-over lifts";
        if (v == 4) {
            r.safety = "Use light weights only";
            r.reps = "12-15 reps";
            if (r.sets > 3) r.sets = 3;
        }
        break;
    case AGE_FIELD:
        if (v != 0) {
            r.safety += (r.safety.empty() ? "" : "; ") + leaf->question;
            if (r.sets > 3) r.sets = 3;
            if (r.reps == "6-10 reps") r.reps = "10-12 reps";
        }
        break;
    }
}

Recommendation generateRecommendation() {
    Recommendation rec;
    for (int i = 0; i < TREE_COUNT; i++) applyLeaf(decide(decisionRoot[i], currentUser), rec);
    for (int j = 0; j < MAX_CHOICES; j++) rec.choice[j] = currentUser.choice[j];
    rec.limitation = currentUser.limitation;
    currentUser.plan = rec.title;
    storeCurrentUser();
    pushRecommendation(rec);
    return rec;
}

bool newRecommendation(Recommendation &rec) {
    UserProfile updatedUser = currentUser;
    if (!askProfileQuestions(updatedUser, "NEW RECOMMENDATION")) return false;
    currentUser = updatedUser;
    rec = generateRecommendation();
    uiHeader("FITNESS RECOMMENDATIONS");
    uiSuccess("New recommendation: " + rec.title);
    return true;
}

int undoRecommendation() {
    Recommendation rec;
    checkStackOwner();
    if (recommendationTop == NULL || recommendationTop->next == NULL) return 0;
    popRecommendation(rec);
    peekRecommendation(rec);
    for (int j = 0; j < MAX_CHOICES; j++) currentUser.choice[j] = rec.choice[j];
    currentUser.limitation = rec.limitation;
    currentUser.plan = rec.title;
    storeCurrentUser();
    return 1;
}

void showRecommendationCard(const Recommendation& rec) {
    uiCard("RECOMMENDED PLAN: " + rec.title,
           {rec.details,
            "Focus     : " + rec.focus,
            "Sets      : " + to_string(rec.sets),
            "Reps      : " + rec.reps,
            "Exercises : " + to_string(rec.exerciseTarget) + " per session",
            "Where     : " + rec.place + " (" + rec.equipment + ")",
            "Schedule  : " + rec.schedule,
            "Safety    : " + (rec.safety.empty() ? string("No restrictions") : rec.safety)},
           STYLE_ACCENT);
}

void recommendationMenu() {
    while (true) {
        uiHeader("FITNESS RECOMMENDATIONS");
        Recommendation rec;
        if (!peekRecommendation(rec)) rec = generateRecommendation();
        showRecommendationCard(rec);

        int ch = uiSelect({"Generate new recommendation (answer questions)",
                           "View decision trees",
                           "Undo last recommendation"}, "Back");
        if (ch == 0) break;
        if (ch == 1) {
            Recommendation newRec;
            if (newRecommendation(newRec)) showRecommendationCard(newRec);
        } else if (ch == 2) {
            uiHeader("DECISION TREES");
            showAllDecisionTrees();
        } else if (ch == 3) {
            if (undoRecommendation()) uiSuccess("Previous recommendation and answers restored.");
            else uiWarning("There is no earlier recommendation to go back to.");
        }
        uiPause();
    }
}

void decisionTreeScreen() {
    uiHeader("DECISION TREES");
    showAllDecisionTrees();
    uiPause();
}

void stackScreen() {
    while (true) {
        int c = uiMenu("STACK (LIFO): RECOMMENDATION HISTORY",
                       {"Push (new recommendation)", "Pop (undo last)", "Peek (top)", "Display stack"});
        if (c == 0) return;
        Recommendation rec;
        if (c == 1) {
            if (newRecommendation(rec)) uiSuccess("Pushed: " + rec.title);
        } else if (c == 2) {
            if (undoRecommendation()) uiSuccess("Popped. Previous plan restored.");
            else uiWarning("Nothing to pop: the stack needs at least two plans.");
        } else if (c == 3) {
            if (peekRecommendation(rec)) uiInfo("Top: " + rec.title);
            else uiWarning("Stack is empty.");
        } else if (c == 4) {
            displayRecommendationStack();
        }
        uiPause();
    }
}



// ---------------- MEMBER 2: EXERCISE LIBRARY (BST), WORKOUT QUEUE ----------------
Exercise exercises[MAX_EXERCISES];
int exerciseCount = 0;

struct BSTNode {
    Exercise data;
    BSTNode* left;
    BSTNode* right;
};
BSTNode* exerciseRoot = NULL;

BSTNode* insertBST(BSTNode* node, Exercise ex) {
    if (node == NULL) {
        BSTNode* newNode = new BSTNode;
        newNode->data = ex;
        newNode->left = newNode->right = NULL;
        return newNode;
    }
    if (ex.id < node->data.id) node->left = insertBST(node->left, ex);
    else if (ex.id > node->data.id) node->right = insertBST(node->right, ex);
    return node;
}

Exercise* searchBST(BSTNode* node, int id) {
    if (node == NULL) return NULL;
    if (node->data.id == id) return &node->data;
    if (id < node->data.id) return searchBST(node->left, id);
    return searchBST(node->right, id);
}

void displayBST(BSTNode* node) {
    if (node == NULL) return;
    displayBST(node->left);
    showLine(to_string(node->data.id) + " - " + node->data.name + " (" + node->data.muscle + ")", STYLE_NORMAL);
    displayBST(node->right);
}

void destroyBST(BSTNode* node) {
    if (node == NULL) return;
    destroyBST(node->left);
    destroyBST(node->right);
    delete node;
}

void saveExercises();

void addExercise(int id, string name, string muscle, string category, int level, int equip, int mins, string description) {
    if (exerciseCount >= MAX_EXERCISES) return;
    Exercise ex;
    ex.id = id;
    ex.name = name;
    ex.muscle = muscle;
    ex.category = category;
    ex.difficulty = level;
    ex.equipment = equip;
    ex.minutes = mins;
    ex.caution = 0;
    ex.description = description;
    exercises[exerciseCount++] = ex;
    exerciseRoot = insertBST(exerciseRoot, ex);
}

void loadExercises() {
    ifstream inFile(DATA_FOLDER + "exercises.txt");
    if (!inFile) {
        addExercise(8, "Romanian Deadlift", "Hamstrings", "Strength", 1, 1, 10, "Hinge at hips with flat back");
        addExercise(4, "Dumbbell Rows", "Back", "Strength", 1, 1, 10, "Pull dumbbells toward waist");
        addExercise(12, "Sun Salutation", "Yoga", "Flexibility", 0, 0, 10, "Flowing yoga sequence");
        addExercise(2, "Squats", "Quadriceps", "Strength", 0, 0, 8, "Bodyweight squat");
        addExercise(1, "Jumping Jacks", "Jump Rope", "Cardio", 0, 0, 5, "Warm up exercise");
        addExercise(3, "Push Ups", "Chest", "Strength", 1, 0, 8, "Keep your body straight");
        addExercise(6, "Bicep Curls", "Biceps", "Strength", 0, 1, 6, "Curl dumbbells with control");
        addExercise(5, "Shoulder Press", "Shoulders", "Strength", 1, 1, 8, "Press dumbbells overhead");
        addExercise(7, "Tricep Dips", "Triceps", "Strength", 1, 0, 6, "Lower and press using chair");
        addExercise(10, "Jogging", "Running", "Cardio", 0, 0, 15, "Steady pace jog");
        addExercise(9, "Glute Bridges", "Glutes", "Strength", 0, 0, 6, "Lift hips and squeeze glutes");
        addExercise(11, "Stationary Bike", "Cycling", "Cardio", 0, 3, 15, "Moderate resistance cycling");
        addExercise(14, "Arm Circles", "Mobility", "Flexibility", 0, 0, 5, "Controlled shoulder mobility");
        addExercise(13, "Hamstring Stretch", "Stretching", "Flexibility", 0, 0, 5, "Hold gentle stretch");
        saveExercises();
        return;
    }
    string lineText;
    while (getline(inFile, lineText) && exerciseCount < MAX_EXERCISES) {
        Exercise ex;
        size_t pos;
        string parts[9];
        int partCount = 0;
        while ((pos = lineText.find('|')) != string::npos && partCount < 8) {
            parts[partCount++] = lineText.substr(0, pos);
            lineText.erase(0, pos + 1);
        }
        parts[partCount++] = lineText;
        if (partCount < 9) continue;
        ex.id = textToInt(parts[0]);
        ex.name = parts[1];
        ex.muscle = parts[2];
        ex.category = parts[3];
        ex.difficulty = textToInt(parts[4]);
        ex.equipment = textToInt(parts[5]);
        ex.minutes = textToInt(parts[6]);
        ex.caution = textToInt(parts[7]);
        ex.description = parts[8];
        exercises[exerciseCount++] = ex;
        exerciseRoot = insertBST(exerciseRoot, ex);
    }
}

void saveExercises() {
    ofstream outFile(DATA_FOLDER + "exercises.txt");
    for (int i = 0; i < exerciseCount; i++) {
        Exercise ex = exercises[i];
        outFile << ex.id << '|' << ex.name << '|' << ex.muscle << '|' << ex.category << '|'
                << ex.difficulty << '|' << ex.equipment << '|' << ex.minutes << '|'
                << ex.caution << '|' << ex.description << '\n';
    }
}

struct QueueNode {
    Exercise data;
    QueueNode* next;
};
QueueNode* queueFront = NULL;
QueueNode* queueRear = NULL;
int queueCount = 0;

void enqueueExercise(Exercise ex) {
    QueueNode* node = new QueueNode;
    node->data = ex;
    node->next = NULL;
    if (queueRear == NULL) queueFront = queueRear = node;
    else {
        queueRear->next = node;
        queueRear = node;
    }
    queueCount++;
}

int dequeueExercise(Exercise &ex) {
    if (queueFront == NULL) return 0;
    QueueNode* temp = queueFront;
    ex = temp->data;
    queueFront = queueFront->next;
    if (queueFront == NULL) queueRear = NULL;
    delete temp;
    queueCount--;
    return 1;
}

void clearWorkoutQueue() {
    Exercise temp;
    while (dequeueExercise(temp)) {
    }
}

Exercise completedExercises[MAX_ITEMS];
int completedCount = 0, skippedCount = 0;
string sessionName = "";

int generateWorkout() {
    clearWorkoutQueue();
    completedCount = 0;
    skippedCount = 0;
    Recommendation rec;
    if (!peekRecommendation(rec)) rec = generateRecommendation();
    sessionName = rec.title;

    int targetCount = 5 + currentUser.choice[4];
    for (int i = 0; i < exerciseCount && queueCount < targetCount; i++) {
        Exercise ex = exercises[i];
        if (ex.difficulty <= currentUser.choice[1] + 1 && (ex.equipment <= currentUser.choice[3] || currentUser.choice[2] == 0)) {
            enqueueExercise(ex);
        }
    }
    if (queueCount == 0) {
        for (int i = 0; i < exerciseCount && queueCount < targetCount; i++) {
            enqueueExercise(exercises[i]);
        }
    }
    return queueCount;
}

void showWorkout() {
    if (queueFront == NULL) {
        showLine("No active workout. Generate one first.", STYLE_WARN);
        return;
    }
    QueueNode* curr = queueFront;
    int idx = 1;
    while (curr != NULL) {
        showLine(to_string(idx++) + ". " + curr->data.name + " - " + to_string(curr->data.minutes) + " min", STYLE_NORMAL);
        curr = curr->next;
    }
}


void showExercisesForCategoryHelper(TreeNode* node, string indent, int isRootSelected, int &foundCount) {
    if (node == NULL) return;

    string exerciseList = "";
    for (int i = 0; i < exerciseCount; i++) {
        if (exercises[i].muscle == node->name || exercises[i].category == node->name) {
            if (exerciseList != "") exerciseList += ", ";
            exerciseList += exercises[i].name;
            foundCount++;
        }
    }

    string text = indent + "- " + node->name;
    if (exerciseList != "") {
        text += ": " + exerciseList;
    } else if (node->firstChild == NULL) {
        text += ": No exercises saved yet";
    }
    showLine(text, exerciseList != "" ? STYLE_GOOD : STYLE_NORMAL);

    showExercisesForCategoryHelper(node->firstChild, indent + "  ", 0, foundCount);
    if (isRootSelected == 0) {
        showExercisesForCategoryHelper(node->nextSibling, indent, 0, foundCount);
    }
}

void showExercisesForCategory(TreeNode* node, int isRootSelected, int &foundCount) {
    showExercisesForCategoryHelper(node, "  ", isRootSelected, foundCount);
}


int recordWorkout();

void runWorkout() {
    if (queueFront == NULL) {
        int made = generateWorkout();
        uiSuccess("Workout generated: " + sessionName);
        uiInfo("Exercises in session: " + to_string(made));
    }
    if (queueFront == NULL) return;

    while (queueFront != NULL) {
        Exercise ex = queueFront->data;
        uiCard("CURRENT EXERCISE", {ex.name, ex.description, "About " + to_string(ex.minutes) + " min"},
               STYLE_ACCENT);
        int ch = uiSelect({"Mark completed", "Skip exercise"}, "Stop session", "WORKOUT", false);
        if (ch == 0) break;
        dequeueExercise(ex);
        if (ch == 1) {
            completedExercises[completedCount++] = ex;
            uiSuccess("Marked completed.");
        } else {
            skippedCount++;
            uiWarning("Exercise skipped.");
        }
    }
    showLine("Completed: " + to_string(completedCount) + " | Skipped: " + to_string(skippedCount), STYLE_TITLE);
}

void exerciseLibraryMenu() {
    while (true) {
        int ch = uiMenu("EXERCISE LIBRARY", {"Display all exercises", "Search exercise by ID (BST)", "Add exercise"});
        if (ch == 0) break;
        if (ch == 1) {
            uiSection("All exercises (sorted by ID)");
            displayBST(exerciseRoot);
        } else if (ch == 2) {
            int id = uiReadInt("Exercise ID", 1, 99999);
            Exercise* found = searchBST(exerciseRoot, id);
            if (found != NULL)
                uiCard(found->name, {"Muscle: " + found->muscle, "Category: " + found->category, found->description});
            else
                uiError("Not found.");
        } else if (ch == 3) {
            int id = uiReadInt("New ID", 1, 99999);
            if (searchBST(exerciseRoot, id) != NULL) {
                uiError("That ID already exists.");
            } else if (exerciseCount >= MAX_EXERCISES) {
                uiError("Exercise storage full.");
            } else {
                string name = uiReadText("Name", 30);
                string muscle = uiReadText("Muscle", 30);
                string category = uiReadText("Category", 30);
                string desc = uiReadText("Description", 55);
                addExercise(id, name, muscle, category, 0, 0, 8, desc);
                saveExercises();
                uiSuccess("Exercise added.");
            }
        }
        uiPause();
    }
}

void workoutMenu() {
    while (true) {
        uiHeader("WORKOUT MANAGER");
        int ch = uiSelect({"Generate workout session", "View current session", "Start / complete / skip workout",
                           "Save completed session to history", "Exercise library"}, "Back");
        if (ch == 0) break;
        if (ch == 1) {
            int made = generateWorkout();
            uiSuccess("Workout generated: " + sessionName);
            uiInfo("Exercises in session: " + to_string(made));
            uiPause();
        } else if (ch == 2) {
            uiSection("Current session");
            showWorkout();
            uiPause();
        } else if (ch == 3) {
            runWorkout();
            uiPause();
        } else if (ch == 4) {
            if (recordWorkout()) uiSuccess("Workout saved in history.");
            else uiWarning("No completed exercises to save.");
            uiPause();
        } else if (ch == 5) {
            exerciseLibraryMenu();
        }
    }
}


// ---------------- MEMBER 3: DOUBLY LINKED LIST HISTORY, GENERAL TREE ----------------
struct HistoryNode {
    WorkoutRecord data;
    HistoryNode* prev;
    HistoryNode* next;
};
HistoryNode* historyHead = NULL;
HistoryNode* historyTail = NULL;
int historyCount = 0;
int nextHistoryId = 1;

string todayDate() {
    time_t now = time(0);
    tm* t = localtime(&now);
    char dateBuffer[20];
    strftime(dateBuffer, sizeof(dateBuffer), "%Y-%m-%d", t);
    return dateBuffer;
}

void insertHistoryEnd(WorkoutRecord rec) {
    HistoryNode* newNode = new HistoryNode;
    newNode->data = rec;
    newNode->next = NULL;
    newNode->prev = historyTail;
    if (historyTail != NULL) historyTail->next = newNode;
    else historyHead = newNode;
    historyTail = newNode;
    historyCount++;
}

HistoryNode* searchHistory(int recordId) {
    HistoryNode* curr = historyHead;
    while (curr != NULL) {
        if (curr->data.id == recordId && curr->data.userId == currentUser.id) return curr;
        curr = curr->next;
    }
    return NULL;
}

int deleteHistory(int id) {
    HistoryNode* target = searchHistory(id);
    if (target == NULL) return 0;
    if (target->prev != NULL) target->prev->next = target->next;
    else historyHead = target->next;
    if (target->next != NULL) target->next->prev = target->prev;
    else historyTail = target->prev;
    delete target;
    historyCount--;
    return 1;
}

int updateHistory(int id, string name, int minutes) {
    HistoryNode* target = searchHistory(id);
    if (target == NULL)
        return 0;
    target->data.name = name;
    target->data.minutes = minutes;
    target->data.calories =  (int)(minutes * currentUser.weight * 0.08);
     if (target->data.done == target->data.total)
    target->data.status = "Completed";
else
    target->data.status = "Partial";
    return 1;
}


void displayHistoryList() {
    HistoryNode* curr = historyHead;
    int found = 0;
    while (curr != NULL) {
        if (curr->data.userId == currentUser.id) {
            showLine(padText(to_string(curr->data.id), 5) +
                     padText(curr->data.date, 12) +
                     padText(curr->data.name, 26) +
                     padText(to_string(curr->data.minutes) + " min", 9) +
                     padText(to_string(curr->data.calories) + " cal", 9) +
                     curr->data.status,
                     curr->data.status == "Completed" ? STYLE_GOOD : STYLE_WARN);
            found = 1;
        }
        curr = curr->next;
    }
    if (found == 0) showLine("No workout history.", STYLE_WARN);
}


void saveHistory() {
    ofstream outFile(DATA_FOLDER + "workout_history.txt");
    for (HistoryNode* curr = historyHead; curr != NULL; curr = curr->next) {
        WorkoutRecord rec = curr->data;
        outFile << rec.id << '|' << rec.userId << '|' << rec.date << '|' << rec.name << '|'
                << rec.minutes << '|' << rec.calories << '|' << rec.done << '|'
                << rec.total << '|' << rec.status << '\n';
    }
}

void loadHistory() {
    ifstream inFile(DATA_FOLDER + "workout_history.txt");
    if (!inFile) return;
    string lineText;
    while (getline(inFile, lineText)) {
        string parts[9];
        int partCount = 0;
        size_t pos;
        while ((pos = lineText.find('|')) != string::npos && partCount < 8) {
            parts[partCount++] = lineText.substr(0, pos);
            lineText.erase(0, pos + 1);
        }
        parts[partCount++] = lineText;
        if (partCount < 9) continue;
        WorkoutRecord rec;
        rec.id = textToInt(parts[0]);
        rec.userId = textToInt(parts[1]);
        rec.date = parts[2];
        rec.name = parts[3];
        rec.minutes = textToInt(parts[4]);
        rec.calories = textToInt(parts[5]);
        rec.done = textToInt(parts[6]);
        rec.total = textToInt(parts[7]);
        rec.status = parts[8];
        insertHistoryEnd(rec);
        if (rec.id >= nextHistoryId) nextHistoryId = rec.id + 1;
    }
}

int recordWorkout() {
    if (completedCount == 0) {
        return 0;
    }
    WorkoutRecord rec;
    rec.id = nextHistoryId++;
    rec.userId = currentUser.id;
    rec.date = todayDate();
    rec.name = sessionName;
    rec.minutes = 0;
    rec.calories = 0;
    rec.done = completedCount;
    rec.total = completedCount + skippedCount;
    rec.status = (skippedCount == 0) ? "Completed" : "Partial";
    for (int i = 0; i < completedCount; i++) {
        rec.minutes += completedExercises[i].minutes;
        rec.calories += (int)(completedExercises[i].minutes * currentUser.weight * 0.08);
    }
    insertHistoryEnd(rec);
    saveHistory();
    completedCount = 0;
    skippedCount = 0;
    return 1;
}

TreeNode* fitnessRoot = NULL;
int nextTreeId = 1;

TreeNode* createTreeNode(string categoryName) {
    TreeNode* node = new TreeNode;
    node->id = nextTreeId++;
    node->name = categoryName;
    node->firstChild = NULL;
    node->nextSibling = NULL;
    return node;
}

void addTreeChild(TreeNode* parentNode, string categoryName) {
    if (parentNode == NULL || categoryName == "") return;
    TreeNode* child = createTreeNode(categoryName);
    if (parentNode->firstChild == NULL) {
        parentNode->firstChild = child;
    } else {
        TreeNode* temp = parentNode->firstChild;
        while (temp->nextSibling != NULL) {
            temp = temp->nextSibling;
        }
        temp->nextSibling = child;
    }
}

TreeNode* findTreeId(TreeNode* node, int id) {
    if (node == NULL) return NULL;
    if (node->id == id) return node;
    TreeNode* found = findTreeId(node->firstChild, id);
    if (found != NULL) return found;
    return findTreeId(node->nextSibling, id);
}

void displayFitnessTree(TreeNode* node, string indent, int depth) {
    if (node == NULL) return;
    int style = STYLE_NORMAL;
    if (depth == 1) style = STYLE_TITLE;
    else if (depth == 2) style = STYLE_ACCENT;
    else if (depth >= 3) style = STYLE_GOOD;

    showLine(indent + "- " + node->name + " [ID: " + to_string(node->id) + "]", style);
    displayFitnessTree(node->firstChild, indent + "  ", depth + 1);
    displayFitnessTree(node->nextSibling, indent, depth);
}

void deleteFitnessTree(TreeNode* node) {
    if (node == NULL) return;
    deleteFitnessTree(node->firstChild);
    deleteFitnessTree(node->nextSibling);
    delete node;
}

void buildFitnessTree() {
    fitnessRoot = createTreeNode("Fitness");


    addTreeChild(fitnessRoot, "Strength Training");
    TreeNode* strengthNode = fitnessRoot->firstChild;
    addTreeChild(strengthNode, "Upper Body");
    addTreeChild(strengthNode, "Lower Body");

    TreeNode* upperNode = strengthNode->firstChild;
    addTreeChild(upperNode, "Chest");
    addTreeChild(upperNode, "Back");
    addTreeChild(upperNode, "Shoulders");
    addTreeChild(upperNode, "Biceps");
    addTreeChild(upperNode, "Triceps");

    TreeNode* lowerNode = upperNode->nextSibling;
    addTreeChild(lowerNode, "Quadriceps");
    addTreeChild(lowerNode, "Hamstrings");
    addTreeChild(lowerNode, "Glutes");


    addTreeChild(fitnessRoot, "Cardio");
    TreeNode* cardioNode = strengthNode->nextSibling;
    addTreeChild(cardioNode, "Running");
    addTreeChild(cardioNode, "Cycling");
    addTreeChild(cardioNode, "Jump Rope");


    addTreeChild(fitnessRoot, "Flexibility");
    TreeNode* flexNode = cardioNode->nextSibling;
    addTreeChild(flexNode, "Yoga");
    addTreeChild(flexNode, "Stretching");
    addTreeChild(flexNode, "Mobility");
}



struct Stats { int sessions = 0, minutes = 0, calories = 0, done = 0, total = 0; };
Stats userStats(int userId) {
    Stats s;
    for (HistoryNode* curr = historyHead; curr != NULL; curr = curr->next) {
        if (curr->data.userId == userId) {
            s.sessions++;
            s.minutes += curr->data.minutes;
            s.calories += curr->data.calories;
            s.done += curr->data.done;
            s.total += curr->data.total;
        }
    }
    return s;
}





void historyMenu() {
    while (true) {
        int ch = uiMenu("WORKOUT HISTORY", {"Display workout history", "Search workout record by ID",
                                            "Update workout record", "Delete workout record",
                                            "Show history statistics"});
        if (ch == 0) break;
        if (ch == 1) {
            uiSection("Your workouts (oldest first)");
            displayHistoryList();
        } else if (ch == 2) {
            int recordId = uiReadInt("Record ID", 1, 999999);
            HistoryNode* found = searchHistory(recordId);
            if (found != NULL)
                uiCard("Workout " + to_string(found->data.id),
                       {"Workout : " + found->data.name, "Date    : " + found->data.date,
                        "Duration: " + to_string(found->data.minutes) + " minutes",
                        "Calories: " + to_string(found->data.calories)});
            else
                uiError("Workout Not Found");
        } else if (ch == 3) {
            int recordId = uiReadInt("Record ID", 1, 999999);
            if (searchHistory(recordId) == NULL) {
                uiError("Workout Not Found");
            } else {
                string name = uiReadText("New workout name", 28);
                int minutes = uiReadInt("Minutes", 1, 500);

                updateHistory(recordId, name, minutes);
                saveHistory();
                uiSuccess("Workout record updated.");
            }
        } else if (ch == 4) {
            int recordId = uiReadInt("Record ID", 1, 999999);
            if (deleteHistory(recordId)) {
                saveHistory();
                uiSuccess("Workout record deleted.");
            } else {
                uiError("Workout Not Found");
            }
        } else if (ch == 5) {
            Stats s = userStats(currentUser.id);
            uiCard("HISTORY STATISTICS", {"Sessions        : " + to_string(s.sessions),
                                          "Workout minutes : " + to_string(s.minutes),
                                          "Calories burned : " + to_string(s.calories)});
        }
        uiPause();
    }
}

void treeMenu() {
    while (true) {
        uiHeader("FITNESS CATEGORIES (GENERAL TREE)");
        displayFitnessTree(fitnessRoot, "  ", 0);
        cout << "\n";
        string text = uiReadLine("Category ID to see exercises (B = Back)");
        if (text == "B" || text == "b") break;

        bool digits = !text.empty();
        for (char c : text) digits = digits && c >= '0' && c <= '9';
        if (!digits || textToInt(text) < 1 || textToInt(text) > 99999) {
            uiError("Enter a category ID number, or B to go back.");
            uiPause();
            continue;
        }
        TreeNode* selected = findTreeId(fitnessRoot, textToInt(text));
        if (selected == NULL) {
            uiError("Category not found.");
        } else {
            int foundCount = 0;
            uiSection("Exercises under " + selected->name);
            showExercisesForCategory(selected, 1, foundCount);
        }
        uiPause();
    }
}