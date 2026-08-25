import tkinter as tk
from tkinter import ttk
import serial
import serial.tools.list_ports
import struct

HEADER = b'\xAA'


class MotorController:
    def __init__(self, root):
        self.root = root
        self.root.title("XIAO Drone Motor Controller")
        self.ser = None

        # COM port selection
        top = tk.Frame(root)
        top.pack(pady=10)
        tk.Label(top, text="COM:").pack(side=tk.LEFT)
        self.com_var = tk.StringVar()
        self.com_combo = ttk.Combobox(top, textvariable=self.com_var, width=30)
        self.com_combo['values'] = [p.device for p in serial.tools.list_ports.comports()]
        self.com_combo.pack(side=tk.LEFT)
        tk.Button(top, text="Connect", command=self.connect).pack(side=tk.LEFT)
        tk.Button(top, text="ALL STOP", command=self.all_stop,
                  bg="red", fg="white").pack(side=tk.LEFT, padx=5)

        # Sliders
        self.motor_vars = [tk.IntVar(value=0) for _ in range(4)]
        labels = ["Motor A", "Motor B", "Motor C", "Motor D"]
        slider_frame = tk.Frame(root)
        slider_frame.pack(pady=20)
        self.val_labels = []
        for i in range(4):
            col = tk.Frame(slider_frame)
            col.pack(side=tk.LEFT, padx=10)
            slider = tk.Scale(col, from_=255, to=-255, orient=tk.VERTICAL,
                              length=250, width=30, resolution=1,
                              variable=self.motor_vars[i],
                              command=lambda v, idx=i: self.send(idx))
            slider.set(0)
            slider.pack()
            tk.Label(col, text=labels[i]).pack()
            val_label = tk.Label(col, text="0")
            val_label.pack()
            self.val_labels.append(val_label)

        self.status = tk.Label(root, text="Not connected", anchor=tk.W)
        self.status.pack(fill=tk.X, side=tk.BOTTOM)

    def connect(self):
        port = self.com_var.get()
        if not port:
            self.status.config(text="Select a COM port")
            return
        try:
            self.ser = serial.Serial(port, 115200, timeout=1)
            self.status.config(text=f"Connected to {port}")
        except Exception as e:
            self.status.config(text=f"Connect error: {e}")

    def all_stop(self):
        for v in self.motor_vars:
            v.set(0)
        self.send(0)

    def send(self, idx):
        values = [v.get() for v in self.motor_vars]
        for i, lbl in enumerate(self.val_labels):
            lbl.config(text=str(values[i]))
        if not self.ser or not self.ser.is_open:
            return
        try:
            payload = struct.pack('<hhhh', *values)
            self.ser.write(HEADER + payload)
        except Exception as e:
            self.status.config(text=f"Write error: {e}")


if __name__ == "__main__":
    root = tk.Tk()
    app = MotorController(root)
    root.mainloop()
