"""Лабораторна робота №5: веб-додаток Streamlit для аналізу індексів VCI, TCI, VHI.

Запуск:  streamlit run app.py
"""
import numpy as np
import pandas as pd
import plotly.express as px
import plotly.graph_objects as go
import streamlit as st

from vhi_data import UKR_NAMES, load_data

st.set_page_config(page_title='VHI України', page_icon='🌾', layout='wide')

INDICES = {
    'VHI': 'VHI: індекс здоров\'я рослинності',
    'VCI': 'VCI: індекс стану рослинності',
    'TCI': 'TCI: температурний індекс',
}
PROVINCES = list(UKR_NAMES.values())


@st.cache_data(show_spinner='Завантаження даних NOAA...')
def get_data():
    return load_data()


df = get_data()
YEAR_MIN, YEAR_MAX = int(df['Year'].min()), int(df['Year'].max())
DEFAULTS = {
    'index': 'VHI',
    'province': PROVINCES[0],
    'weeks': (1, 52),
    'years': (YEAR_MIN, YEAR_MAX),
    'sort_asc': False,
    'sort_desc': False,
}

for key, value in DEFAULTS.items():
    st.session_state.setdefault(key, value)


def reset_filters():
    """Повертає всі інтерактивні елементи до початкових значень."""
    for key, value in DEFAULTS.items():
        st.session_state[key] = value


st.title('Індекси стану рослинності в областях України')
st.caption('Дані NOAA STAR (Vegetation Health), середні значення по області, щотижнево. '
           'Лабораторна робота №5, Грек Анастасія, ФБ-з41.')

controls, results = st.columns([1, 3], gap='large')

# ---------------------------------------------------------------- Колонка з елементами керування
with controls:
    st.subheader('Фільтри')
    st.selectbox('Часовий ряд', list(INDICES), key='index', format_func=lambda k: INDICES[k])
    st.selectbox('Область', PROVINCES, key='province')
    st.slider('Інтервал тижнів', 1, 52, key='weeks')
    st.slider('Інтервал років', YEAR_MIN, YEAR_MAX, key='years')
    st.markdown('**Сортування таблиці**')
    st.checkbox('За зростанням', key='sort_asc')
    st.checkbox('За спаданням', key='sort_desc')
    st.button('Скинути фільтри', on_click=reset_filters, type='primary', width='stretch')

index = st.session_state['index']
province = st.session_state['province']
week_from, week_to = st.session_state['weeks']
year_from, year_to = st.session_state['years']

period = df[df['Week'].between(week_from, week_to) & df['Year'].between(year_from, year_to)]
selected = period[period['province'] == province][['Year', 'Week', index]].reset_index(drop=True)

# Сортування: якщо увімкнено обидва чекбокси, сортування не застосовується і показується попередження.
sort_warning = None
if st.session_state['sort_asc'] and st.session_state['sort_desc']:
    sort_warning = 'Обрано обидва варіанти сортування, тому дані показано в хронологічному порядку. Залиште один.'
    table = selected
elif st.session_state['sort_asc']:
    table = selected.sort_values(index, ascending=True)
elif st.session_state['sort_desc']:
    table = selected.sort_values(index, ascending=False)
else:
    table = selected

# ---------------------------------------------------------------- Колонка з результатами
with results:
    st.subheader(f'{index}: {province} область, тижні {week_from}–{week_to}, {year_from}–{year_to} рр.')
    if selected.empty:
        st.warning('За обраними фільтрами немає даних.')
        st.stop()

    m1, m2, m3, m4 = st.columns(4)
    m1.metric('Середнє', f'{selected[index].mean():.2f}')
    m2.metric('Медіана', f'{selected[index].median():.2f}')
    m3.metric('Мінімум', f'{selected[index].min():.2f}')
    m4.metric('Максимум', f'{selected[index].max():.2f}')

    tab_table, tab_chart, tab_compare = st.tabs(['📋 Таблиця', '📈 Графік', '📊 Порівняння областей'])

    with tab_table:
        if sort_warning:
            st.warning(sort_warning)
        st.dataframe(table, width='stretch', hide_index=True, height=460,
                     column_config={index: st.column_config.NumberColumn(format='%.2f')})
        st.caption(f'Записів: {len(table)}')

    with tab_chart:
        # Ряд розривається між роками, бо тижні обмежені інтервалом: дати поза інтервалом не з'єднуються лінією.
        series = selected.copy()
        series['Дата'] = pd.to_datetime(series['Year'].astype(str) + '-1', format='%Y-%j') + \
            pd.to_timedelta((series['Week'] - 1) * 7, unit='D')
        gaps = series[['Year']].drop_duplicates().assign(Week=np.nan, **{index: np.nan})
        gaps['Дата'] = pd.to_datetime((gaps['Year'] + 1).astype(str) + '-01-01') - pd.Timedelta(days=1)
        if (week_from, week_to) != (1, 52):
            series = pd.concat([series, gaps]).sort_values('Дата')
        fig = go.Figure()
        fig.add_trace(go.Scatter(x=series['Дата'], y=series[index], mode='lines', name=index,
                                 line=dict(color='#2a7f62', width=1.6), connectgaps=False,
                                 hovertemplate='%{x|%Y}, тиждень %{customdata}<br>' + index + ': %{y:.2f}',
                                 customdata=series['Week']))
        if index == 'VHI':
            fig.add_hrect(y0=0, y1=15, fillcolor='red', opacity=0.08, line_width=0,
                          annotation_text='екстремальна посуха', annotation_position='bottom left')
            fig.add_hrect(y0=15, y1=35, fillcolor='orange', opacity=0.08, line_width=0,
                          annotation_text='помірна посуха', annotation_position='bottom left')
        fig.add_hline(y=selected[index].mean(), line_dash='dash', line_color='gray',
                      annotation_text=f'середнє {selected[index].mean():.1f}')
        fig.update_layout(height=480, xaxis_title='Рік', yaxis_title=index, margin=dict(t=30),
                          yaxis_range=[0, 100])
        st.plotly_chart(fig, width='stretch')

        yearly = selected.groupby('Year')[index].mean().reset_index()
        fig_y = px.bar(yearly, x='Year', y=index, color=index, color_continuous_scale='RdYlGn',
                       range_color=[0, 100], title=f'Середній {index} за роками (тижні {week_from}–{week_to})')
        fig_y.update_layout(height=320, margin=dict(t=40), xaxis_title='Рік')
        st.plotly_chart(fig_y, width='stretch')

    with tab_compare:
        stats = (period.groupby('province')[index].agg(['mean', 'min', 'max']).reset_index()
                 .sort_values('mean', ascending=False))
        stats['Область'] = np.where(stats['province'] == province, 'обрана', 'інші')
        rank = int(np.flatnonzero(stats['province'].to_numpy() == province)[0]) + 1
        fig_c = px.bar(stats, x='mean', y='province', orientation='h', color='Область', text='mean',
                       color_discrete_map={'обрана': '#d62728', 'інші': '#9ab8d8'},
                       hover_data={'min': ':.2f', 'max': ':.2f', 'Область': False},
                       labels={'mean': f'Середній {index}', 'province': '', 'min': 'мінімум', 'max': 'максимум'})
        fig_c.update_traces(texttemplate='%{text:.1f}', textposition='outside')
        lo, hi = stats['mean'].min(), stats['mean'].max()
        pad = max((hi - lo) * 0.25, 1.0)
        fig_c.add_vline(x=period[index].mean(), line_dash='dash', line_color='black',
                        annotation_text=f'Україна: {period[index].mean():.1f}', annotation_position='top')
        fig_c.update_layout(height=720, yaxis={'categoryorder': 'total ascending'}, margin=dict(t=30),
                            legend_title_text='', xaxis_range=[max(lo - pad, 0), min(hi + pad, 100)])
        st.plotly_chart(fig_c, width='stretch')
        st.caption(f'{province} область посідає {rank} місце з {len(stats)} за середнім {index} '
                   f'за обраний період. Вісь X масштабовано, щоб було видно різницю між областями; '
                   f'мінімум і максимум показуються при наведенні.')

        heat = (period.groupby(['province', 'Year'])[index].mean().unstack())
        heat = heat.loc[stats['province']]
        fig_h = px.imshow(heat, color_continuous_scale='RdYlGn', zmin=0, zmax=100, aspect='auto',
                          labels={'x': 'Рік', 'y': '', 'color': index},
                          title=f'Середній {index} по областях і роках')
        fig_h.update_layout(height=720, margin=dict(t=40))
        st.plotly_chart(fig_h, width='stretch')
