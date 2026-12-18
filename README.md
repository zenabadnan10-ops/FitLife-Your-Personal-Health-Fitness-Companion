# FitLife - Personal Health & Fitness Companion

FitLife is a console-based fitness planner written in C++. You register a profile, answer a few questions about your goals and limits, and the program builds a personalised workout plan, runs your workout one exercise at a time, and keeps a history of your sessions.

It was built as a Data Structures and Algorithms (DSA) group project, so every major feature is backed by a hand-written data structure instead of ready-made containers.

## Features

- **Accounts and profiles:** register, log in with a User ID, update your details, delete your account.
- **Personalised recommendations:** answer 8 questions (goal, experience, environment, equipment, workout days, duration, style, physical limitation) and get a plan with sets, reps, weekly schedule and safety notes. Age also adjusts the plan.
- **Undo:** go back to your previous recommendation and answers.
- **Workout manager:** generate a session, then mark each exercise as completed or skipped.
- **Exercise library:** browse, search by ID and add exercises.
- **Workout history:** view, search, update and delete past sessions, with total minutes and estimated calories.
- **Fitness categories:** browse a category tree (Strength, Cardio, Flexibility) and see the exercises under each.
- **Terminal UI:** coloured menus, arrow-key navigation, progress bars and a dashboard panel. Colours, Unicode symbols and animations can be switched off in Display Options.
- **File storage:** all data is saved in plain text files, so it is kept between runs.

## Data structures used

| Data structure | Where it is used |
|---|---|
| Decision tree | Turns your answers (and age) into a recommendation |
| Stack (linked list) | Recommendation history and undo |
| Binary search tree | Exercise library, search by ID |
| Queue (linked list) | The active workout session |
| Doubly linked list | Workout history (view, search, update, delete) |
| General tree (first-child / next-sibling) | Fitness categories |

## Project structure

```
FitLife/
├── FITLIFE_UI.cpp        # Main file: main(), menus, screens, terminal UI
├── FITLIFE_DSA.cpp       # Data structures, recommendation logic, save/load
└── data/
    ├── users.txt             # Registered users
    ├── exercises.txt         # Exercise library
    └── workout_history.txt   # Saved workout sessions
```

- `FITLIFE_UI.cpp` is the only file you compile. It includes `FITLIFE_DSA.cpp` with `#include`, so both files must be in the same folder.
- If `exercises.txt` is missing, the program creates it with 14 default exercises.
- The `data` folder is created automatically on start-up if it does not exist.

## Requirements

- A C++ compiler with C++11 support (g++, or Visual Studio)
- Windows, Linux or macOS
- A terminal with colour and UTF-8 support (Windows Terminal or the VS Code terminal work well)

## Build and run

1. Clone the repository and open a terminal in the project folder:

   ```bash
   git clone <your-repository-url>
   cd FitLife
   ```

2. Compile the UI file only:

   ```bash
   g++ -std=c++11 FITLIFE_UI.cpp -o fitlife
   ```

   Do not compile `FITLIFE_DSA.cpp` on its own. It is included automatically.

3. Run it from the project folder, so the program can find the `data` folder:

   ```bash
   ./fitlife          # Linux / macOS
   .\fitlife.exe      # Windows
   ```

## How to use

1. Choose **Register**, enter your details and answer the preference questions. Write down the **User ID** shown at the end.
2. Next time choose **Log in** and enter that User ID.
3. Open **Fitness Recommendations** to see your plan. You can generate a new one, view the decision trees or undo the last recommendation.
4. Open **Workout Manager**, generate a session, then start it and mark each exercise as completed or skipped.
5. Choose **Save completed session to history**, otherwise the session is not stored.
6. Check **Workout History** and **Fitness Categories** to see your progress.
7. Press **B** to go back in any menu.

**Controls:** use the up/down arrow keys and Enter, or press the number or letter shown beside an option.

## Notes

- Calories are an estimate: `minutes x weight (kg) x 0.08` per exercise.
- The login screen mentions a demo user with ID 1. It only works if that user exists in `data/users.txt`.
- This is a learning project. The plans are general suggestions and not medical advice. Talk to a professional if you have a health condition or injury.

## Authors

Zenab Adnan
Fatima Zahra
Maheen Malik