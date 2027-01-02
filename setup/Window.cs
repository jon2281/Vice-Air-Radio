// Vice Air Radio R5.5.1 · GPL-3.0-or-later
using System;
using System.Drawing;
using System.IO;
using System.Reflection;
using System.Threading;
using System.Windows.Forms;

[assembly: AssemblyTitle("Vice Air Setup")]
[assembly: AssemblyVersion("5.5.1.0")]
internal sealed class SetupWindow : Form
{
    readonly TextBox directory = new TextBox();
    readonly Label status = new Label();
    readonly Button browse = new Button(), install = new Button();
    readonly ProgressBar bar = new ProgressBar();
    readonly CheckBox guest = new CheckBox();
    readonly Label guestHint = new Label();
    bool busy, done;

    void LabelAt(string text, Color color, float size, int top, int height, int width = 550)
    {
        var label = new Label { Text = text, ForeColor = color, BackColor = Color.Transparent,
            Font = new Font("Segoe UI", size, FontStyle.Regular) };
        label.SetBounds(24, top, width, height);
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

    internal SetupWindow()
    {
        Text = "Vice Air Setup";
        StartPosition = FormStartPosition.CenterScreen;
        FormBorderStyle = FormBorderStyle.FixedDialog;
        MaximizeBox = false;
        Font = new Font("Segoe UI", 10f);
        ClientSize = new Size(600, 474);
        DoubleBuffered = true;
        BackColor = Color.FromArgb(16, 24, 40);
        ForeColor = Color.White;
        AutoScaleMode = AutoScaleMode.Dpi;
        AutoScaleDimensions = new SizeF(96, 96);
        var mint = Color.FromArgb(85, 240, 221);
        var pale = Color.FromArgb(203, 218, 237);
        LabelAt("WINDOWS   /   R5.5.1", mint, 10, 19, 23);
        LabelAt("Vice Air Radio", Color.White, 23, 42, 46);
        LabelAt("Phone player   ·   DJ Nina   ·   Pause menu reports", pale, 10, 92, 25);
        LabelAt("Choose your Tequila or Vodka folder with VISE", Color.White, 11, 142, 27);
        directory.SetBounds(27, 179, 438, 29);
        directory.AccessibleName = "Runner folder";
        Controls.Add(directory);
        ButtonAt(browse, "Browse…", pale, 477, 175, 95);
        browse.Click += delegate {
            using (var picker = new OpenFileDialog {
                Title = "Choose your runner or launcher",
                Filter = "Runner or launcher|tequila-launcher.exe;tequila.exe;vodka-continued.exe;vodka.exe;victory.exe;vodka-continued-launcher.exe;vodka-launcher.exe",
                CheckFileExists = true
            }) {
                if (picker.ShowDialog(this) == DialogResult.OK)
                    try { directory.Text = Installer.RunnerRoot(Path.GetDirectoryName(picker.FileName)); }
                    catch (Exception ex) { directory.Text = ""; status.Text = ex.Message; }
            }
        };
        var card = new Panel { BackColor = Color.FromArgb(28, 42, 64) };
        card.SetBounds(27, 228, 545, 88);
        Controls.Add(card);
        guest.SetBounds(16, 10, 513, 27);
        guest.Checked = true;
        guest.Text = " DJ Nina   ·   96 prerecorded lines";
        guest.ForeColor = mint;
        guest.Font = new Font("Segoe UI", 10.5f, FontStyle.Bold);
        guest.AccessibleName = "Include DJ Nina recordings";
        card.Controls.Add(guest);
        guestHint.SetBounds(37, 39, 492, 44);
        guestHint.ForeColor = pale;
        card.Controls.Add(guestHint);
        guest.CheckedChanged += delegate { UpdateGuestHint(); };
        UpdateGuestHint();
        status.SetBounds(24, 333, 550, 54);
        status.ForeColor = pale;
        status.Text = "Close the game first. Setup keeps existing settings, favorites and mixes. Changed files are backed up in Vice Air Backups.";
        Controls.Add(status);
        bar.SetBounds(27, 390, 545, 6);
        Controls.Add(bar);
        LabelAt("AI writing is optional in Studio", pale, 10, 419, 29, 338);
        ButtonAt(install, "Install or update", mint, 410, 413, 162);
        install.Enabled = false;
        directory.TextChanged += delegate { install.Enabled = !String.IsNullOrWhiteSpace(directory.Text); };
        install.Click += delegate { if (done) Close(); else StartInstall(); };
        FormClosing += delegate(object sender, FormClosingEventArgs e) { e.Cancel = busy; };
        Shown += delegate { browse.Focus(); };
    }

    void UpdateGuestHint()
    {
        guestHint.Text = guest.Checked ?
            "Plays without an AI model. To turn Nina off later, reopen Setup, clear this box and install again." :
            "Setup skips Nina and moves matching recordings to your backup. Your custom recordings stay in place.";
    }

    protected override void OnPaint(PaintEventArgs e)
    {
        base.OnPaint(e);
        float sx = ClientSize.Width / 600f, sy = ClientSize.Height / 474f;
        using (var pen = new Pen(Color.FromArgb(48, 64, 89), Math.Max(1, sy)))
            e.Graphics.DrawLine(pen, 27*sx, 126*sy, 572*sx, 126*sy);
        int[] wave = {5, 10, 18, 13, 6, 11, 24, 18, 9, 4, 10, 15, 7, 3};
        using (var mint = new SolidBrush(Color.FromArgb(85, 240, 221)))
        using (var peach = new SolidBrush(Color.FromArgb(255, 175, 143)))
            for (int i=0; i<wave.Length; ++i)
                e.Graphics.FillRectangle(i<9?mint:peach, (465+i*8)*sx, (53-wave[i])*sy, 4*sx, 2*wave[i]*sy);
    }

    void StartInstall()
    {
        string folder = directory.Text;
        bool includeGuest = guest.Checked;
        busy = true;
        directory.Enabled = browse.Enabled = install.Enabled = guest.Enabled = false;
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
                    }, includeGuest);
            } catch (Exception e) { error = e.Message; }
            BeginInvoke(new Action(delegate {
                busy = false;
                install.Enabled = true;
                if (error != null) {
                    browse.Enabled = directory.Enabled = guest.Enabled = true;
                    status.Text = "Setup stopped. Check the folder or package and try again.";
                    MessageBox.Show(this, error, Text, MessageBoxButtons.OK, MessageBoxIcon.Warning);
                    return;
                }
                done = true;
                bar.Value = 100;
                install.Text = "Done";
                status.Text = (backup == null ? "Vice Air is already up to date." : "Installation complete.") +
                    " Select your player in Custom Radio Settings. For optional AI writing, open Studio and choose Nina’s desk.";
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
