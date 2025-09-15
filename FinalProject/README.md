Title: Final Project: Lens Management Tool
Name: Hao Chen
CS5008: Data Structures and Algorithms

# Lens Manager GUI Application

This project is a command-line and graphical application for managing a database of camera lenses. It allows users to add new lens entries, view all lenses, apply various filters, and sort lens data by price. The program uses C for backend processing and Python (Tkinter) for the graphical user interface.

## Technologies Used

- C (data parsing and filtering)
- Python 3 (GUI implementation with Tkinter)
- CSV (as the primary data storage format)
- macOS environment (tested and developed)

## Features

### C Program
- Load lens information from a CSV file
- Filter lenses by:
  - Brand
  - Focal length category (wide/standard/telephoto)
  - Aperture
  - New and used price range
- Sort by multiple properties (default mode)
- Outputs results to the terminal (used internally by Python GUI)

### Python GUI
- Add new lenses through a form interface
- View all lenses in a scrollable window
- Apply filters using checkboxes and input ranges:
  - Brand
  - Focal length category
  - Aperture threshold
  - New price range
- Sort filtered results by new price (ascending or descending)
- Reset view to show all lenses at any time

## Folder Structure

```
FinalProject/
├── lens_manager.c              # C source file for lens data handling
├── lens_manager (or lens_manager.exe)
│                               # Compiled C executable used by the GUI
├── lenses.csv                  # Main CSV database storing lens information
├── lensGUI.py                  # Python GUI application using Tkinter
└── README.md                   # Project documentation
```

All files should be kept in the same directory for the program to function correctly.

---
## Program Flow
```
START GUI (lensGUI.py)
│
├── [Show All Lenses]
│     └── Python: show_all() → run_c_mode("show")
│     └── C: load_lenses("lenses.csv")
│     └── C: sort_lenses(mode=0)  // default logic: brand > mount > focal > aperture > price
│     └── C: print_lenses() → stdout
│     └── Python: capture stdout → insert into output_box
│
├── [Sort Price ↑]
│     └── Python: sort_price_asc() → run_c_mode("sort_new")
│     └── C: load_lenses(), sort_lenses(mode=1)  // new_price ascending
│     └── C: print_lenses() → stdout
│     └── Python: capture stdout → display
│
├── [Sort Price ↓]
│     └── Python: sort_price_desc() → run_c_mode("sort_new")
│     └── C: load_lenses(), sort_lenses(mode=1), print_lenses() → stdout
│     └── Python: split lines → reverse data lines (keep header/divider) → display
│
├── [Add New Lens]
│     └── Python: open_add_lens_window()  
│     └── User: fill in Brand, Mount, Focal, Aperture, New/Used Price → Submit  
│     └── Python: append new CSV row via csv.writer  
│     └── Python: win.destroy() → show_all()  
│     └── (follows Show All flow)  
│
├── [Filter Lenses]
│     └── Python: open_filter_window()  
│     └── User: checkBrand[], checkMount[], checkFocalCats[], enter New/Used Price, Aperture → Apply  
│     └── Python: build  
│         brands   = "Canon,Nikon,..." or ""  
│         mounts   = "EF,RF,..." or ""  
│         cats     = "1,3" or ""  
│         new_min  = "0", new_max = "10000000"  
│         used_min = "0", used_max = "10000000"  
│         aper     = "22"  
│     └── Python: run_c_mode("filter", brands, mounts, cats, new_min, new_max, used_min, used_max, aper)  
│     └── C: parse brand_list, mount_list, cats[], numeric filters  
│     └── C: filter_combined(...) → print_lenses(filtered) → stdout  
│     └── Python: capture stdout → display  
│
└── [Exit]
      └── Python: root.quit() → close window  
```

## How to Run

### Step 1: Compile the C Program

Open a terminal in the `FinalProject` directory and compile the C source code:

**For macOS/Linux:**
```bash
gcc lens_manager.c -o lens_manager
```

**For Windows (MinGW):**
```bash
gcc lens_manager.c -o lens_manager.exe
```

This creates an executable (`lens_manager` or `lens_manager.exe`) that is called by the Python GUI for data operations.

---

### Step 2: Ensure Python 3 and Tkinter Are Installed

Make sure Python 3 is installed on your system. Tkinter is included by default with most Python installations.

To verify Tkinter is available:
```bash
python3 -m tkinter
```

If a small test window appears, you are ready. If not, you may need to install it:

- On macOS:
  ```bash
  brew install python-tk
  ```

- On Ubuntu/Debian:
  ```bash
  sudo apt-get install python3-tk
  ```

- On Windows:
  Tkinter is included in the standard Python 3 installer.

---

### Step 3: Run the GUI Application

Once the C program is compiled and `lenses.csv` exists in the same folder, launch the GUI with:

```bash
python3 lensGUI.py
```

Or on Windows:

```bash
python lensGUI.py
```

This will open the graphical interface where you can:

- View all lenses (sorted by brand, mount, focal length, aperture, and price)
- Add new lenses to the database
- Filter by brand, mount, focal length category, aperture, and price
- Sort filtered results by new price (ascending or descending)
- Reset to display the full lens list

