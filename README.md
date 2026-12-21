# Ashen Arena – MAT501

A third-person combat arena developed in **Unreal Engine 5.8 using C++**, featuring a custom Behaviour Tree system for enemy decision-making.

## Project Overview

Ashen Arena is a small third-person combat game developed for the MAT501 Applied Mathematics and Artificial Intelligence module at Abertay University.

The project explores how a single custom C++ Behaviour Tree architecture can produce different enemy personalities through configurable parameters and behaviour logic.

Three enemy types were implemented:

- **Berserker:** An aggressive enemy that prioritises approaching and attacking the player.
- **Guardian:** A defensive enemy that can block incoming attacks and counterattack.
- **Warden:** A boss enemy with multiple attack patterns and a health-dependent second phase.

## Technologies Used

- Unreal Engine 5.8
- C++
- Unreal Engine Gameplay Framework
- Custom Behaviour Tree implementation
- Visual Studio

## AI Architecture

The project uses a custom Behaviour Tree implemented in C++, rather than relying on Unreal Engine's built-in Behaviour Tree editor.

The architecture consists of:

- **Selector Node:** Evaluates behaviour branches in priority order.
- **Sequence Node:** Executes child nodes in sequence, requiring each step to succeed.
- **Condition Node:** Checks whether a specific condition is satisfied.
- **Action Node:** Executes gameplay actions such as movement, attacking and defensive behaviour.
- **Blackboard:** Stores information shared between AI components.

The main decision-making process is managed by `ACombatAIController`. During each controller tick, the target and relevant combat information are updated before the Behaviour Tree is evaluated.

The same underlying architecture is reused across all three enemy types, with different configurations determining their behaviour.

## Enemy Behaviour

### Berserker
- Prioritises aggressive combat.
- Uses faster movement and shorter recovery periods.
- Can increase its movement speed and combo length at low health.

### Guardian
- Checks whether the player is attacking and within blocking range.
- Uses a directional check to determine whether the incoming attack is in front.
- Blocks eligible attacks and can counterattack.

### Warden
- Uses different attacks depending on its current phase.
- Transitions into Phase 2 when its health reaches the configured threshold.
- Changes movement speed and attack recovery behaviour during the second phase.

## Evaluation System

A C++ evaluation system was implemented to collect combat performance data during gameplay.

The system records:

- Trial ID and enemy type
- Fight duration
- Number of attack sequences
- Successful hits
- Enemy damage dealt and received
- Player damage received
- Trial outcome

The results are exported to a CSV file for further analysis and comparison of the three enemy behaviours.

## Project Structure

```text
AI_Project/
├── Config/
├── Content/
├── Source/
├── AI_Project.uproject
├── .gitignore
├── .gitattributes
└── README.md
```

Generated Unreal Engine and Visual Studio folders are excluded from the repository where possible.

## Requirements

- Unreal Engine 5.8
- Visual Studio with the required Unreal Engine C++ development components
- Windows operating system

## Running the Project

1. Clone or download this repository.
2. Open `AI_Project.uproject` using Unreal Engine 5.8.
3. Allow Unreal Engine to generate project files and build the required C++ modules if prompted.
4. Compile the project.
5. Open the main game level and run the project.

If Unreal Engine asks to rebuild missing modules, ensure the required Visual Studio C++ toolchain is installed.


**Project:** Ashen Arena  
**Engine:** Unreal Engine 5.8  
**Language:** C++  
**Module:** MAT501 – Applied Mathematics and Artificial Intelligence
