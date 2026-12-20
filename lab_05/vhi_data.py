"""Завантаження та підготовка даних VCI/TCI/VHI (NOAA) для областей України (на основі лабораторної №2)."""
import glob
import os
import re
import urllib.request
from datetime import datetime
from io import StringIO

import pandas as pd

DATA_DIR = os.path.join(os.path.dirname(os.path.abspath(__file__)), 'data')
URL_TEMPLATE = ('https://www.star.nesdis.noaa.gov/smcd/emb/vci/VH/get_TS_admin.php'
                '?country=UKR&provinceID={pid}&year1=1981&year2=2024&type=Mean')
PROVINCE_IDS = range(1, 28)
HEADERS = ['Year', 'Week', 'SMN', 'SMT', 'VCI', 'TCI', 'VHI', 'empty']
VALUE_COLS = ['SMN', 'SMT', 'VCI', 'TCI', 'VHI']

UKR_NAMES = {
    1: 'Вінницька', 2: 'Волинська', 3: 'Дніпропетровська', 4: 'Донецька', 5: 'Житомирська',
    6: 'Закарпатська', 7: 'Запорізька', 8: 'Івано-Франківська', 9: 'Київська', 10: 'Кіровоградська',
    11: 'Луганська', 12: 'Львівська', 13: 'Миколаївська', 14: 'Одеська', 15: 'Полтавська',
    16: 'Рівненська', 17: 'Сумська', 18: 'Тернопільська', 19: 'Харківська', 20: 'Херсонська',
    21: 'Хмельницька', 22: 'Черкаська', 23: 'Чернівецька', 24: 'Чернігівська',
    25: 'Республіка Крим', 26: 'м. Київ', 27: 'м. Севастополь',
}
# NOAA ID (англійська абетка) -> ID за українською абеткою
NOAA_TO_UKR = {
    1: 22, 2: 24, 3: 23, 4: 25, 5: 3, 6: 4, 7: 8, 8: 19, 9: 20, 10: 21, 11: 9, 12: 26, 13: 10, 14: 11,
    15: 12, 16: 13, 17: 14, 18: 15, 19: 16, 20: 27, 21: 17, 22: 18, 23: 6, 24: 1, 25: 2, 26: 7, 27: 5,
}


def existing_file(province_id, data_dir=DATA_DIR):
    files = sorted(glob.glob(os.path.join(data_dir, f'vhi_id_{province_id}_*.csv')))
    return files[-1] if files else None


def download_vhi(province_id, data_dir=DATA_DIR):
    """Завантажує файл області, якщо його ще немає. Ім'я містить дату й час завантаження."""
    os.makedirs(data_dir, exist_ok=True)
    old = existing_file(province_id, data_dir)
    if old:
        return old
    stamp = datetime.now().strftime('%Y-%m-%d_%H-%M-%S')
    path = os.path.join(data_dir, f'vhi_id_{province_id}_{stamp}.csv')
    with urllib.request.urlopen(URL_TEMPLATE.format(pid=province_id), timeout=60) as resp:
        content = resp.read()
    with open(path + '.part', 'wb') as f:
        f.write(content)
    os.replace(path + '.part', path)
    return path


def read_vhi_file(path):
    with open(path, encoding='utf-8', errors='ignore') as f:
        text = f.read()
    noaa_id = int(re.search(r'Province=\s*(\d+):', text.splitlines()[0]).group(1))
    df = pd.read_csv(StringIO(re.sub(r'<[^>]+>', '', text)), header=None, names=HEADERS, skiprows=2,
                     skipinitialspace=True, on_bad_lines='skip')
    df = df.drop(columns='empty')
    df = df[pd.to_numeric(df['Year'], errors='coerce').notna()].apply(pd.to_numeric, errors='coerce')
    df[['Year', 'Week']] = df[['Year', 'Week']].astype(int)
    df['noaa_id'] = noaa_id
    return df


def load_data(data_dir=DATA_DIR):
    """Повертає очищений DataFrame: province_id, province, Year, Week, VCI, TCI, VHI."""
    frames = [read_vhi_file(download_vhi(pid, data_dir)) for pid in PROVINCE_IDS]
    df = pd.concat(frames, ignore_index=True)
    df[VALUE_COLS] = df[VALUE_COLS].mask(df[VALUE_COLS] < 0)
    df = df.dropna(subset=['VCI', 'TCI', 'VHI'], how='all')
    df[VALUE_COLS] = df.groupby('noaa_id')[VALUE_COLS].transform(lambda s: s.interpolate(limit_direction='both'))
    df['province_id'] = df['noaa_id'].map(NOAA_TO_UKR)
    df['province'] = df['province_id'].map(UKR_NAMES)
    cols = ['province_id', 'province', 'Year', 'Week', 'VCI', 'TCI', 'VHI']
    return df[cols].sort_values(['province_id', 'Year', 'Week']).reset_index(drop=True)
