# Лабораторна робота №2. Наука про дані: підготовчий етап

## Завдання
**Частина 1** ([`lab2_part1_vhi.ipynb`](lab2_part1_vhi.ipynb)): дані VHI-індексу NOAA для областей України.
- завантаження файлів для кожної області через `urllib` з датою й часом у назві файлу,
  захист від повторного завантаження та колізій;
- зчитування у `pandas.DataFrame`, очищення (HTML-теги, порожній стовпець, пропуски `-1`);
- переіндексація областей з англійської абетки (NOAA) на українську;
- вибірки: ряд VHI за рік, за діапазон років для кількох областей, min/max/середнє/медіана, посушливі роки.

**Частина 2** ([`lab2_part2_power.ipynb`](lab2_part2_power.ipynb)): датасет
[Individual Household Electric Power Consumption](https://archive.ics.uci.edu/dataset/235/individual+household+electric+power+consumption).
- очищення даних, вибірки за умовами, профілювання часу кожної процедури через `timeit`;
- нормування та стандартизація, коефіцієнти кореляції Пірсона та Спірмена, One Hot Encoding.

Ноутбуки збережено з виконаними комірками: результати видно прямо на GitHub.

## Вимоги
- Python 3.10+ (перевірено на Python 3.13)
- Доступ до інтернету: дані завантажуються автоматично при першому запуску
  - NOAA: `https://www.star.nesdis.noaa.gov/smcd/emb/vci/VH/get_TS_admin.php` (27 файлів, ~2 МБ);
  - UCI: `https://archive.ics.uci.edu/static/public/235/individual+household+electric+power+consumption.zip` (~20 МБ архів, ~130 МБ після розпакування).
- ~1 ГБ вільної оперативної пам'яті для частини 2.

Дані зберігаються в теці `data/` (вона в `.gitignore`). Повторний запуск використовує вже завантажені файли.

## Налаштування середовища та запуск
```bash
cd lab_02
python -m venv venv
source venv/bin/activate          # Windows: venv\Scripts\activate
pip install -r requirements.txt
jupyter notebook                  # відкрити lab2_part1_vhi.ipynb або lab2_part2_power.ipynb, Run All
```
Виконати ноутбук без інтерфейсу:
```bash
jupyter nbconvert --to notebook --execute --inplace lab2_part1_vhi.ipynb
```
