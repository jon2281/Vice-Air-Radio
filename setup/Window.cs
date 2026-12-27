// Vice Air Radio R5.2.1 · GPL-3.0-or-later
using System;
using System.Drawing;
using System.IO;
using System.Reflection;
using System.Threading;
using System.Windows.Forms;

[assembly: AssemblyTitle("Vice Air Setup")]
[assembly: AssemblyVersion("5.2.1.0")]
internal sealed class SetupWindow : Form
{
    readonly TextBox directory = new TextBox();
    readonly Label status = new Label();
    readonly Button browse = new Button(), install = new Button();
    readonly ProgressBar bar = new ProgressBar();
    bool busy, done;

    void LabelAt(string text, Color color, float size, int top, int height)
    {
        var label = new Label { Text = text, ForeColor = color, Font = new Font("Segoe UI", size, FontStyle.Regular) };
        label.SetBounds(24, top, 514, height);
        Controls.Add(label);
    }

    void ButtonAt(Button button, string text, Color color, int left, int top, int width)
    {
        button.Text = text;
        button.FlatStyle = FlatStyle.Flat;
        button.FlatAppearance.BorderSize = 0;
        button.BackColor = color;
        button.ForeColor = Color.FromArgb(17, 24, 38);
        button.SetBounds(left, top, width, 34);
        Controls.Add(button);
    }

    SetupWindow()
    {
        Text = "Vice Air Setup";
        StartPosition = FormStartPosition.CenterScreen;
        FormBorderStyle = FormBorderStyle.FixedDialog;
        MaximizeBox = false;
        Font = new Font("Segoe UI", 10f);
        ClientSize = new Size(564, 372);
        BackColor = Color.FromArgb(16, 24, 40);
        ForeColor = Color.White;
        AutoScaleMode = AutoScaleMode.Dpi;
        AutoScaleDimensions = new SizeF(96, 96);
        var mint = Color.FromArgb(85, 240, 221);
        var pale = Color.FromArgb(203, 218, 237);
        LabelAt("WINDOWS   /   R5.2.1", mint, 10, 20, 23);
        LabelAt("Vice Air Radio", Color.White, 22, 43, 46);
        LabelAt("Radio phone   ·   Studio voices   ·   After Hours   ·   Cutscene pause", pale, 10, 97, 26);
        LabelAt("Choose the runner folder with VISE installed", Color.White, 11, 137, 27);
        directory.SetBounds(27, 172, 402, 29);
        directory.AccessibleName = "Runner folder";
        Controls.Add(directory);
        ButtonAt(browse, "Browse…", pale, 441, 168, 95);
        browse.Click += delegate {
            using (var picker = new OpenFileDialog {
                Title = "Choose your runner or launcher",
                Filter = "Runner or launcher|vodka-continued.exe;vodka.exe;victory.exe;vodka-continued-launcher.exe;vodka-launcher.exe",
                CheckFileExists = true
            }) {
                if (picker.ShowDialog(this) == DialogResult.OK)
                    directory.Text = Path.GetDirectoryName(picker.FileName);
            }
        };
        status.SetBounds(24, 220, 514, 56);
        status.ForeColor = pale;
        status.Text = "Close the game first. Setup keeps existing settings, favorites and mixes. Changed files are backed up in Vice Air Backups.";
        Controls.Add(status);
        bar.SetBounds(27, 280, 509, 6);
        Controls.Add(bar);
        ButtonAt(install, "Install or update", mint, 374, 309, 162);
        install.Enabled = false;
        directory.TextChanged += delegate { install.Enabled = !String.IsNullOrWhiteSpace(directory.Text); };
        install.Click += delegate { if (done) Close(); else StartInstall(); };
        FormClosing += delegate(object sender, FormClosingEventArgs e) { e.Cancel = busy; };
        Shown += delegate { browse.Focus(); };
    }

    void StartInstall()
    {
        string folder = directory.Text;
        busy = true;
        directory.Enabled = browse.Enabled = install.Enabled = false;
        bar.Value = 0;
        status.Text = "Checking the package and backing up changes…";
        ThreadPool.QueueUserWorkItem(delegate {
            string backup = null, error = null;
            try {
                backup = Installer.Apply(Path.Combine(Application.StartupPath, "payload"), folder,
                    delegate(int count, int total) {
                        if (count == total || count % 10 == 0) BeginInvoke(new Action(delegate {
                            status.Text = "Installing and verifying files   " + count + " / " + total;
                            bar.Value = count * 100 / total;
                        }));
                    });
            } catch (Exception e) { error = e.Message; }
            BeginInvoke(new Action(delegate {
                busy = false;
                install.Enabled = true;
                if (error != null) {
                    browse.Enabled = directory.Enabled = true;
                    status.Text = "Setup stopped. Check the folder or package and try again.";
                    MessageBox.Show(this, error, Text, MessageBoxButtons.OK, MessageBoxIcon.Warning);
                    return;
                }
                done = true;
                bar.Value = 100;
                install.Text = "Done";
                status.Text = (backup == null ? "Vice Air is already up to date." : "Installation complete.") +
                    " Choose your player in Custom Radio and tune to Custom in a car.";
                if (backup != null) MessageBox.Show(this, "Vice Air is ready. Your restore instructions are in\n\n" +
                    backup, Text, MessageBoxButtons.OK, MessageBoxIcon.Information);
            }));
        });
    }

    [STAThread]
    static void Main()
    {
        Application.EnableVisualStyles();
        Application.SetCompatibleTextRenderingDefault(false);
        using (var gate = new Mutex(false, @"Local\ViceAirRadioSetup521")) {
            try {
                if (!gate.WaitOne(0)) {
                    MessageBox.Show("Vice Air Setup is already running.");
                    return;
                }
            } catch (AbandonedMutexException) { }
            try { Application.Run(new SetupWindow()); }
            finally { gate.ReleaseMutex(); }
        }
    }
}
