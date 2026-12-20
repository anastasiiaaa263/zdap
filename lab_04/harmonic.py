"""Лабораторна робота №4: інтерактивна гармоніка з шумом та фільтрацією.

Запуск:  python harmonic.py
"""
import numpy as np
import matplotlib.pyplot as plt
from matplotlib.widgets import Slider, CheckButtons, Button
from scipy.signal import butter, filtfilt

# --- Початкові параметри -----------------------------------------------------
INIT = {
    'amplitude': 1.0,         # амплітуда A
    'frequency': 0.5,         # частота f, Гц (ω = 2πf)
    'phase': 0.0,             # фазовий зсув φ, рад
    'noise_mean': 0.0,        # середнє шуму
    'noise_covariance': 0.1,  # дисперсія шуму
    'cutoff': 2.0,            # частота зрізу фільтра, Гц
    'order': 4,               # порядок фільтра
}
T_MAX = 10.0                  # тривалість сигналу, с
N_POINTS = 1000               # кількість відліків
t = np.linspace(0, T_MAX, N_POINTS)
FS = (N_POINTS - 1) / T_MAX   # частота дискретизації, Гц

rng = np.random.default_rng()


def generate_noise(noise_mean, noise_covariance, size=N_POINTS):
    """Нормальний шум із заданими середнім та дисперсією."""
    return rng.normal(noise_mean, np.sqrt(noise_covariance), size)


def harmonic_with_noise(amplitude, frequency, phase, noise_mean, noise_covariance,
                        show_noise, noise=None):
    """Гармоніка y(t) = A*sin(2πf*t + φ) з накладеним шумом.

    noise - заздалегідь згенерований шум. Якщо його передано, він використовується повторно,
    тому зміна параметрів гармоніки не змінює шум. Якщо не передано, генерується новий.
    Повертає (чиста гармоніка, сигнал для відображення, шум).
    """
    clean = amplitude * np.sin(2 * np.pi * frequency * t + phase)
    if noise is None:
        noise = generate_noise(noise_mean, noise_covariance)
    signal = clean + noise if show_noise else clean
    return clean, signal, noise


def lowpass_filter(signal, cutoff, order):
    """НЧ-фільтр Баттерворта, застосований двічі (filtfilt), щоб не було фазового зсуву."""
    nyq = FS / 2
    b, a = butter(int(order), min(cutoff / nyq, 0.99), btype='low')
    return filtfilt(b, a, signal)


INSTRUCTIONS = (
    'Інструкція: слайдери A, f, φ змінюють гармоніку (шум залишається тим самим); '
    'слайдери μ та σ² генерують новий шум (гармоніка не змінюється).\n'
    'Слайдери «Зріз» та «Порядок» налаштовують НЧ-фільтр Баттерворта. '
    'Чекбокси вмикають/вимикають шум, відфільтрований сигнал та еталонну чисту гармоніку.\n'
    '«Reset» відновлює початкові параметри, «Новий шум» генерує інший шум з тими ж μ та σ².'
)


class HarmonicApp:
    def __init__(self):
        self.noise = generate_noise(INIT['noise_mean'], INIT['noise_covariance'])
        self.fig = plt.figure(figsize=(13, 9))
        self.fig.canvas.manager.set_window_title('Лабораторна робота №4: гармоніка з шумом')
        self.fig.subplots_adjust(left=0.07, right=0.97, top=0.95, bottom=0.42, hspace=0.35)
        self.ax_sig = self.fig.add_subplot(2, 1, 1)
        self.ax_flt = self.fig.add_subplot(2, 1, 2, sharex=self.ax_sig)

        self.line_signal, = self.ax_sig.plot(t, t * 0, color='tab:blue', lw=1, label='Зашумлена гармоніка')
        self.line_clean_top, = self.ax_sig.plot(t, t * 0, color='tab:orange', lw=1.5, ls='--',
                                                label='Чиста гармоніка')
        self.ax_sig.set_title('Вхідний сигнал')
        self.ax_sig.set_ylabel('y(t)')
        self.ax_sig.grid(alpha=0.3)
        self.ax_sig.legend(loc='upper right')

        self.line_filtered, = self.ax_flt.plot(t, t * 0, color='tab:green', lw=1.8, label='Відфільтрована')
        self.line_clean_bot, = self.ax_flt.plot(t, t * 0, color='tab:orange', lw=1.2, ls='--',
                                                label='Чиста гармоніка (еталон)')
        self.ax_flt.set_title('Результат фільтрації')
        self.ax_flt.set_xlabel('t, с')
        self.ax_flt.set_ylabel('y(t)')
        self.ax_flt.grid(alpha=0.3)
        self.ax_flt.legend(loc='upper right')
        self.err_text = self.ax_flt.text(0.01, 0.95, '', transform=self.ax_flt.transAxes, va='top',
                                         bbox=dict(boxstyle='round', fc='white', alpha=0.8))

        self._build_widgets()
        self.update()

    def _slider(self, rect, label, vmin, vmax, init, callback, step=None):
        s = Slider(self.fig.add_axes(rect), label, vmin, vmax, valinit=init, valstep=step)
        s.on_changed(callback)
        return s

    def _build_widgets(self):
        x, w, h = 0.12, 0.33, 0.025
        self.s_amp = self._slider([x, 0.33, w, h], 'Амплітуда A', 0.1, 5.0, INIT['amplitude'], self.on_harmonic)
        self.s_freq = self._slider([x, 0.29, w, h], 'Частота f, Гц', 0.05, 5.0, INIT['frequency'], self.on_harmonic)
        self.s_phase = self._slider([x, 0.25, w, h], 'Фаза φ, рад', -np.pi, np.pi, INIT['phase'], self.on_harmonic)
        self.s_mean = self._slider([x, 0.19, w, h], 'Середнє шуму μ', -1.0, 1.0, INIT['noise_mean'], self.on_noise)
        self.s_cov = self._slider([x, 0.15, w, h], 'Дисперсія σ²', 0.0, 1.0, INIT['noise_covariance'], self.on_noise)

        x2 = 0.62
        self.s_cut = self._slider([x2, 0.33, 0.3, h], 'Зріз, Гц', 0.1, 20.0, INIT['cutoff'], self.on_filter)
        self.s_order = self._slider([x2, 0.29, 0.3, h], 'Порядок', 1, 8, INIT['order'], self.on_filter, step=1)

        self.checks = CheckButtons(self.fig.add_axes([x2 - 0.08, 0.13, 0.2, 0.13]),
                                   ['Показати шум', 'Показати фільтр', 'Показати еталон'],
                                   [True, True, True])
        self.checks.on_clicked(lambda _: self.update())

        self.btn_reset = Button(self.fig.add_axes([0.80, 0.21, 0.12, 0.04]), 'Reset')
        self.btn_reset.on_clicked(self.reset)
        self.btn_noise = Button(self.fig.add_axes([0.80, 0.15, 0.12, 0.04]), 'Новий шум')
        self.btn_noise.on_clicked(self.on_noise)

        self.fig.text(0.07, 0.02, INSTRUCTIONS, fontsize=9, va='bottom')

    # --- Обробники подій --------------------------------------------------------
    def on_harmonic(self, _):
        self.update()

    def on_noise(self, _):
        self.noise = generate_noise(self.s_mean.val, self.s_cov.val)
        self.update()

    def on_filter(self, _):
        self.update()

    def reset(self, _):
        sliders = [self.s_amp, self.s_freq, self.s_phase, self.s_mean, self.s_cov, self.s_cut, self.s_order]
        for s in sliders:
            s.eventson = False
            s.reset()
            s.eventson = True
        for i, state in enumerate(self.checks.get_status()):
            if not state:
                self.checks.set_active(i)
        self.noise = generate_noise(INIT['noise_mean'], INIT['noise_covariance'])
        self.update()

    def update(self):
        show_noise, show_filter, show_clean = self.checks.get_status()
        clean, signal, self.noise = harmonic_with_noise(
            self.s_amp.val, self.s_freq.val, self.s_phase.val,
            self.s_mean.val, self.s_cov.val, show_noise, noise=self.noise)
        noisy = clean + self.noise
        filtered = lowpass_filter(noisy, self.s_cut.val, self.s_order.val)

        self.line_signal.set_ydata(signal)
        self.line_signal.set_label('Зашумлена гармоніка' if show_noise else 'Чиста гармоніка')
        self.line_signal.set_color('tab:blue')
        self.line_clean_top.set_ydata(clean)
        self.line_clean_top.set_visible(show_clean and show_noise)
        self.line_filtered.set_ydata(filtered)
        self.line_filtered.set_visible(show_filter)
        self.line_clean_bot.set_ydata(clean)
        self.line_clean_bot.set_visible(show_clean)
        self.ax_sig.legend(loc='upper right')

        mse_noisy = np.mean((noisy - clean) ** 2)
        mse_filt = np.mean((filtered - clean) ** 2)
        self.err_text.set_text(f'MSE шуму: {mse_noisy:.4f}\nMSE після фільтра: {mse_filt:.4f}')

        lim = max(np.abs(noisy).max(), self.s_amp.val) * 1.1
        for ax in (self.ax_sig, self.ax_flt):
            ax.set_ylim(-lim, lim)
        self.fig.canvas.draw_idle()


def main():
    app = HarmonicApp()
    plt.show()
    return app


if __name__ == '__main__':
    main()
