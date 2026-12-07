# Shelter-ing
### Hurricane Shelter and Evacuee Coordinator

## Project Overview

Shelter-ing is a C++ console-based hurricane shelter management system developed to assist with the organization and coordination of shelters and evacuees during hurricane emergencies.

This system allows administrators to register shelters, manage evacuee information, monitor shelter capacity, organize waiting lists and perform evacuee transfers.

This project demonstrates the practical application of data structures and algorithms in solving a real-world management problem.

**Course:** CIT234 - Data Structures and Algorithms  
**Project Type:** Final Project  
**Language:** C++17

---

## Project Objectives

- Develop a system for managing hurricane shelters and evacuees.
- Apply different data structures to organize information efficiently.
- Implement searching, sorting and traversal algorithms.
- Manage shelter capacity and waiting lists.
- Demonstrate how data structures can support emergency coordination.

---

## System Features

### Shelter Management
- Register new shelters.
- Assign shelter capacities.
- View registered shelters.
- Monitor available spaces and occupancy.

### Evacuee Management
- Register evacuees.
- Assign unique identification numbers.
- Automatically determine priority status.
- Search evacuees by name.
- Transfer evacuees between shelters.
- Discharge evacuees.
- View all registered evacuees.

### Waiting List Management
- Maintain separate priority and normal queues.
- Automatically promote waiting evacuees when spaces become available.

### Reports and Analysis
- Generate shelter capacity reports.
- Compare insertion sort and selection sort.
- Display Binary Search Tree height.
- Benchmark sorting algorithms using different input sizes.

### Data Persistence
- Save information in a JSON file.
- Load previously saved records when restarting the program.

---

## Data Structures Implemented

| Data Structure | Application |
|---|---|
| Singly Linked List | Stores shelters and shelter occupants |
| Linked Queue | Manages priority and normal waiting lists |
| Binary Search Tree | Organizes evacuees by name and ID |

## Algorithms Implemented

- BST Insertion
- BST Deletion
- BST Prefix Search
- BST In-order Traversal
- Insertion Sort
- Selection Sort
- BST Height Calculation
- Sorting Performance Benchmarking

---

## Technologies Used

- C++17
- Standard Template Library (STL)
- JSON file storage
- Command-line interface

---

## Installation and Execution

### Requirements

- C++ compiler supporting C++17
- Terminal or command prompt

### Compilation

```bash
g++ -std=c++17 -Wall shelter-ing.cpp -o shelter-ing
```

### Execution

Linux/macOS:

```bash
./shelter-ing
```

Windows:

```bash
shelter-ing.exe
```

---

## Data Storage

The system uses `shelter-ing.json` to store:

- Registered shelters
- Shelter capacities
- Evacuee information
- Priority status
- Shelter assignments
- Waiting and placement status

Data is loaded when the application starts and saved when changes are made.

---

## Testing

The following functionality can be tested:

- Registering shelters with different capacities.
- Registering evacuees with different priority conditions.
- Searching for evacuees using name prefixes.
- Adding evacuees to waiting lists when shelters are full.
- Automatically promoting waiting evacuees when spaces become available.
- Transferring evacuees between shelters.
- Discharging evacuees.
- Saving and reloading application data.
- Comparing sorting algorithm performance.

---

## Project Limitations

- The application currently uses a console-based interface.
- The Binary Search Tree is not self-balancing.
- JSON data is handled using custom parsing functions.
- The system does not provide real-time weather information.

---

## AI Usage

Claude assisted in the following for this project:
It was used for debugging C++ syntax errors, and structuring comment documentation in the code. 

It was also asked questions related to ideas for the topic however those questions didn't contribute anything to the final idea

## AI Prompts

"For this project would it be possible to implement things I know from Kaggle? I do want to incorporate my kaggl-ing knowledge unless its a bad idea"

"void selectionSortShelters(vector<Shelter*>& a, long& comparisons, long& moves) {
    for (int i = 0; i < (int)a.size() - 1; i++) {
        int best = i
        for (int j = i + 1; j < (int)a.size(); j++) {
            comparisons++;
            if (remaining(a[j]) > remaining(a[best])) best = j;
        
        if (best != i) { swap(a[i], a[best]); moves++; }
    }
};

... in this section of code I keep getting red lines but even after deleting another '}' it seems like there's another red line afterwards, I  think there might be something wrong  with my section sort. Is it a logic error?"



"Can you teach me a bit more about vectors and refer me to some videos?   I  believe this would help a lot with my project"

---

## Information

**Project:** Shelter-ing  
**Course:** CIT234 - Data Structures and Algorithms  
**Project:** Final Project

Developed as an academic project demonstrating the application of data structures and algorithms to hurricane shelter management.