import tkinter as tk
from tkinter import ttk
import pandas as pd
import matplotlib.pyplot as plt
from matplotlib.backends.backend_tkagg import FigureCanvasTkAgg
import os
import sys

class LatencyDashboard:
    def __init__(self, root):
        self.root = root
        self.root.title("High-Frequency Engine Dashboard")
        self.root.geometry("1000x700")
        header_frame = ttk.Frame(root, padding="10")
        header_frame.pack(fill=tk.X)
        
        ttk.Label(header_frame, text="Engine Latency Monitor", font=("Arial", 16, "bold")).pack(side=tk.LEFT)
        ttk.Button(header_frame, text="Refresh Data", command=self.load_data).pack(side=tk.RIGHT)
        self.figure, self.ax = plt.subplots(figsize=(8, 5), dpi=100)
        self.canvas = FigureCanvasTkAgg(self.figure, master=root)
        self.canvas.get_tk_widget().pack(fill=tk.BOTH, expand=True, padx=10, pady=10)
        self.load_data()

    def load_data(self):
        self.ax.clear()
        script_dir = os.path.dirname(os.path.abspath(__file__))
        filename = os.path.join(script_dir, 'latencies.csv')

        if os.path.exists(filename):
            try:
                # Read CSV
                data = pd.read_csv(filename)
                
               
                if data.empty:
                    self.ax.text(0.5, 0.5, "Data file is empty.\nRun the engine to generate traffic.", 
                                 ha='center', va='center', transform=self.ax.transAxes)
                else:
               
                    self.ax.plot(data['Latency_Microseconds'], label='Raw Latency', color='#1f77b4', alpha=0.5)
                    
                   
                    if len(data) > 50:
                        ma = data['Latency_Microseconds'].rolling(window=50).mean()
                        self.ax.plot(ma, label='50-Avg Trend', color='red', linewidth=2)
                    
                
                    self.ax.set_title("Order Processing Latency")
                    self.ax.set_xlabel("Order Sequence ID")
                    self.ax.set_ylabel("Time (nanoseconds)")
                    self.ax.legend()
                    self.ax.grid(True, linestyle='--', alpha=0.6)
                    
              
                    print(f"Successfully loaded {len(data)} data points from {filename}")
                
            except Exception as e:
                self.ax.text(0.5, 0.5, f"Error reading CSV:\n{e}", 
                             ha='center', va='center', transform=self.ax.transAxes, color='red')
        else:
          
            self.ax.text(0.5, 0.5, f"Waiting for latencies.csv...\n\nLooking in:\n{script_dir}\n\n(Make sure to run the C++ engine first!)", 
                         ha='center', va='center', fontsize=10, transform=self.ax.transAxes)
        self.canvas.draw()
if __name__ == "__main__":
    root = tk.Tk()
    app = LatencyDashboard(root)
    def on_closing():
        plt.close('all')
        root.destroy()
        sys.exit(0)
        
    root.protocol("WM_DELETE_WINDOW", on_closing)
    root.mainloop()