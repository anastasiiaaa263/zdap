# Лабораторна робота №3. Візуалізація даних

## Завдання
1. Обрати датасет з [UCI ML Repository](https://archive.ics.uci.edu/datasets): Multivariate;
   атрибути Categorical, Integer, Real; щонайменше 2 integer/real атрибути; є пропущені значення.
2. Здійснити Data Cleaning.
3. Побудувати графіки залежності одного integer/real атрибута від іншого.
4. Побудувати гістограму кількості елементів у 5 заданих діапазонах.
5. Побудувати графіки за прикладами статті
   [The Art of Effective Visualization of Multi-dimensional Data](https://medium.com/data-science/the-art-of-effective-visualization-of-multi-dimensional-data-6c7202990c57).
6. Побудувати інші корисні графіки; загалом 5–8 графіків.

## Датасет
[**Automobile**](https://archive.ics.uci.edu/dataset/10/automobile) (1985 Auto Imports Database):
205 автомобілів, 26 атрибутів (марка, тип кузова, привід, габарити, параметри двигуна, витрата пального, ціна).
Пропуски позначені `?` у 7 атрибутах. Датасет завантажується з UCI автоматично при першому запуску в теку `data/`.

## Результат
Ноутбук [`lab3_visualization.ipynb`](lab3_visualization.ipynb) (з виконаними комірками) містить:
очищення даних та 8 графіків:
1. scatter + регресія: ціна від потужності;
2. lineplot: економічність від об'єму двигуна (місто / траса);
3. гістограма кількості автомобілів у 5 цінових діапазонах;
4. теплова карта кореляцій;
5. pair plot за типом приводу;
6. bubble chart (маса, ціна, потужність, тип кузова);
7. split violin plot ціни за типом кузова та приводом;
8. середня ціна за виробником.

## Вимоги
- Python 3.10+ (перевірено на Python 3.13)
- Доступ до інтернету при першому запуску (завантаження ~35 КБ з archive.ics.uci.edu)

## Налаштування середовища та запуск
```bash
cd lab_03
python -m venv venv
source venv/bin/activate          # Windows: venv\Scripts\activate
pip install -r requirements.txt
jupyter notebook lab3_visualization.ipynb   # Run All
```
