import tkinter as tk
from tkinter import messagebox
import os
import csv
import subprocess

# === Paths ===
BASE_DIR = os.path.dirname(os.path.abspath(__file__))
CSV_FILE = os.path.join(BASE_DIR, "lenses.csv")
C_EXEC   = os.path.join(BASE_DIR, "lens_manager")  # compiled C executable

def run_c_mode(mode, *args):
    """Invoke the C backend and return its stdout (or error message)."""
    cmd = [C_EXEC, mode] + [str(a) for a in args]
    try:
        return subprocess.check_output(cmd, cwd=BASE_DIR, text=True)
    except subprocess.CalledProcessError as e:
        return f"Error running C tool:\n{e.output}"

# === Main GUI window ===
root = tk.Tk()
root.title("Lens Manager")
root.geometry("1000x500")

# --- Display Panel ---
display_frame = tk.Frame(root)
display_frame.pack(side="right", fill="both", expand=True, padx=10, pady=10)
tk.Label(display_frame, text="Lens List Output", font=("Arial", 12)).pack()
output_box = tk.Text(display_frame, wrap="none", width=80, height=25)
output_box.pack(side="left", fill="both", expand=True)
scroll_y = tk.Scrollbar(display_frame, orient="vertical", command=output_box.yview)
scroll_y.pack(side="right", fill="y")
output_box.config(yscrollcommand=scroll_y.set)

# --- Core operations (call C) ---
def show_all():
    output_box.delete("1.0", tk.END)
    output_box.insert(tk.END, run_c_mode("show"))

def sort_price_asc():
    """Sort by new price ascending."""
    output_box.delete("1.0", tk.END)
    output_box.insert(tk.END, run_c_mode("sort_new"))

def sort_price_desc():
    """Sort by new price descending: call C ascending then reverse lines."""
    raw = run_c_mode("sort_new").splitlines()
    if len(raw) < 3:
        # less than header+divider+data → just show raw
        output_box.delete("1.0", tk.END)
        output_box.insert(tk.END, "\n".join(raw))
        return

    header, divider, *data = raw
    data.reverse()

    output_box.delete("1.0", tk.END)
    output_box.insert(tk.END, header + "\n")
    output_box.insert(tk.END, divider + "\n")
    for line in data:
        output_box.insert(tk.END, line + "\n")

# --- Add‑Lens dialog (unchanged) ---
def open_add_lens_window():
    win = tk.Toplevel(root)
    win.title("Add New Lens")

    brand_var      = tk.StringVar()
    mount_var      = tk.StringVar()
    min_focal_var  = tk.StringVar()
    max_focal_var  = tk.StringVar()
    aperture_var   = tk.StringVar()
    new_price_var  = tk.StringVar()
    used_price_var = tk.StringVar()

    def add_lens():
        brand, mount = brand_var.get().strip(), mount_var.get().strip()
        min_f, max_f = min_focal_var.get().strip(), max_focal_var.get().strip()
        aper, np, up = aperture_var.get().strip(), new_price_var.get().strip(), used_price_var.get().strip()

        if not all([brand, mount, min_f, max_f, aper, np, up]):
            messagebox.showerror("Error", "Please fill in all fields.")
            return

        focal = f"{min_f}mm" if min_f == max_f else f"{min_f}-{max_f}mm"

        try:
            np = f"{float(np):.2f}"
            up = f"{float(up):.2f}"
        except ValueError:
            messagebox.showerror("Error", "Invalid numeric value for price.")
            return

        try:
            with open(CSV_FILE, "a", newline='') as f:
                csv.writer(f).writerow([brand, mount, focal, aper, np, up])
        except Exception as e:
            messagebox.showerror("Error", f"Failed to write CSV:\n{e}")
            return

        messagebox.showinfo("Success", "Lens added.")
        win.destroy()
        show_all()

    labels = ["Brand", "Mount", "Min Focal (mm)", "Max Focal (mm)",
              "Aperture (f/)", "New Price ($)", "Used Price ($)"]
    vars   = [brand_var, mount_var, min_focal_var, max_focal_var, aperture_var, new_price_var, used_price_var]
    for i, text in enumerate(labels):
        tk.Label(win, text=text).grid(row=i, column=0, sticky="e", padx=5, pady=2)
        tk.Entry(win, textvariable=vars[i], width=20).grid(row=i, column=1, padx=5, pady=2)

    tk.Button(win, text="Submit", command=add_lens, bg="green", fg="white") \
      .grid(row=len(labels), column=0, columnspan=2, pady=10)

# --- Filter dialog (multi‑select brand & mount) ---
def open_filter_window():
    win = tk.Toplevel(root)
    win.title("Filter Lenses")

    brand_vars = {b: tk.BooleanVar() for b in
                  ["Canon","Sony","Nikon","Sigma","Tamron","Fujifilm","Panasonic","Olympus","Pentax","Zeiss","Leica"]}
    mount_vars = {m: tk.BooleanVar() for m in
                  ["EF","RF","F","Z","E","X","L","MFT","K","XCD","H"]}
    focal_vars   = {1: tk.BooleanVar(), 2: tk.BooleanVar(), 3: tk.BooleanVar()}
    new_min_var  = tk.StringVar(value="0")
    new_max_var  = tk.StringVar(value="10000000")
    used_min_var = tk.StringVar(value="0")
    used_max_var = tk.StringVar(value="10000000")
    aper_var     = tk.StringVar(value="22")

    row = 0
    tk.Label(win, text="Brand:").grid(row=row, column=0, sticky="w"); row+=1
    for b, v in brand_vars.items():
        tk.Checkbutton(win, text=b, variable=v).grid(row=row, column=0, sticky="w"); row+=1

    tk.Label(win, text="Mount:").grid(row=row, column=0, sticky="w"); row+=1
    for m, v in mount_vars.items():
        tk.Checkbutton(win, text=m, variable=v).grid(row=row, column=0, sticky="w"); row+=1

    tk.Label(win, text="Focal Length Categories:").grid(row=row, column=0, sticky="w"); row+=1
    for num, label in [(1,"≤23mm"),(2,"24–69mm"),(3,"≥70mm")]:
        tk.Checkbutton(win, text=label, variable=focal_vars[num]).grid(row=row, column=0, sticky="w"); row+=1

    tk.Label(win, text="New Price $:").grid(row=row, column=0, sticky="w")
    tk.Entry(win, textvariable=new_min_var, width=8).grid(row=row, column=1, sticky="w")
    tk.Label(win, text="to").grid(row=row, column=1)
    tk.Entry(win, textvariable=new_max_var, width=8).grid(row=row, column=1, sticky="e"); row+=1

    tk.Label(win, text="Used Price $:").grid(row=row, column=0, sticky="w")
    tk.Entry(win, textvariable=used_min_var, width=8).grid(row=row, column=1, sticky="w")
    tk.Label(win, text="to").grid(row=row, column=1)
    tk.Entry(win, textvariable=used_max_var, width=8).grid(row=row, column=1, sticky="e"); row+=1

    tk.Label(win, text="Max Aperture f/:").grid(row=row, column=0, sticky="w")
    tk.Entry(win, textvariable=aper_var, width=8).grid(row=row, column=1, sticky="w"); row+=1

    def apply_filter():
        brands = ",".join(b for b,v in brand_vars.items() if v.get())
        mounts = ",".join(m for m,v in mount_vars.items() if v.get())
        cats   = ",".join(str(i) for i,v in focal_vars.items() if v.get())

        brands = brands or ""
        mounts = mounts or ""
        cats    = cats or ""

        nmin = new_min_var.get()  or "0"
        nmax = new_max_var.get()  or "10000000"
        umin = used_min_var.get() or "0"
        umax = used_max_var.get() or "10000000"
        aper = aper_var.get()     or "22"

        output_box.delete("1.0", tk.END)
        output_box.insert(
            tk.END,
            run_c_mode("filter",
                       brands, mounts, cats,
                       nmin, nmax, umin, umax, aper)
        )
        # win.destroy()

    tk.Button(win, text="Apply Filter", command=apply_filter,
              bg="blue", fg="white").grid(row=row, column=0, columnspan=2, pady=10)

# --- Left menu panel ---
menu = tk.Frame(root)
menu.pack(side="left", padx=20, pady=20, anchor="n")
tk.Label(menu, text="Welcome to Lens Manager", font=("Arial",14)).pack(pady=10)
tk.Button(menu, text="Show All Lenses",    width=20, command=show_all).pack(pady=5)
tk.Button(menu, text="Sort Price ↑",        width=20, command=sort_price_asc).pack(pady=5)
tk.Button(menu, text="Sort Price ↓",        width=20, command=sort_price_desc).pack(pady=5)
tk.Button(menu, text="Add New Lens",       width=20, command=open_add_lens_window).pack(pady=5)
tk.Button(menu, text="Filter Lenses",      width=20, command=open_filter_window).pack(pady=5)
tk.Button(menu, text="Exit",               width=20, command=root.quit).pack(pady=5)

# === Startup ===
show_all()
root.mainloop()
