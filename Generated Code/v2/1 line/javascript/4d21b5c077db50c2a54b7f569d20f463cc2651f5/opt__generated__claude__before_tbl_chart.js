/* vim: set expandtab sw=4 ts=4 sts=4: */

const chart_data = {};
let temp_chart_title;

let currentChart = null;
let currentSettings = null;

const dateTimeCols = [];
const numericCols = [];

function extractDate(dateString) {
    const dateTimeRegExp = /^\d{4}-\d{2}-\d{2} \d{2}:\d{2}:\d{2}$/;
    const dateRegExp = /^\d{4}-\d{2}-\d{2}$/;

    if (dateTimeRegExp.test(dateString)) {
        const [year, month, day, hour, minute, second] = dateString.split(/[-\s:]/);
        return new Date(year, parseInt(month, 10) - 1, day, hour, minute, second);
    } else if (dateRegExp.test(dateString)) {
        const [year, month, day] = dateString.split('-');
        return new Date(year, parseInt(month, 10) - 1, day);
    }
    return null;
}

function PMA_queryChart(data, columnNames, settings) {
    if (document.getElementById('querychart') === null) {
        return;
    }

    const plotSettings = {
        title: {
            text: settings.title,
            escapeHtml: true
        },
        grid: {
            drawBorder: false,
            shadow: false,
            background: 'rgba(0,0,0,0)'
        },
        legend: {
            show: true,
            placement: 'outsideGrid',
            location: 'e'
        },
        axes: {
            xaxis: {
                label: escapeHtml(settings.xaxisLabel)
            },
            yaxis: {
                label: settings.yaxisLabel
            }
        },
        stackSeries: settings.stackSeries
    };

    const factory = new JQPlotChartFactory();
    const chart = factory.createChart(settings.type, "querychart");

    const dataTable = new DataTable();
    if (settings.type === 'timeline') {
        dataTable.addColumn(ColumnType.DATE, columnNames[settings.mainAxis]);
    } else if (settings.type === 'scatter') {
        dataTable.addColumn(ColumnType.NUMBER, columnNames[settings.mainAxis]);
    } else {
        dataTable.addColumn(ColumnType.STRING, columnNames[settings.mainAxis]);
    }

    if (settings.seriesColumn === null) {
        settings.selectedSeries.forEach(element => {
            dataTable.addColumn(ColumnType.NUMBER, columnNames[element]);
        });

        const columnsToExtract = [settings.mainAxis, ...settings.selectedSeries];
        const values = data.map(row => {
            return columnsToExtract.map((col, index) => {
                const value = row[columnNames[col]];
                if (index === 0) {
                    if (settings.type === 'timeline') {
                        return extractDate(value);
                    } else if (settings.type === 'scatter') {
                        return parseFloat(value);
                    } else {
                        return value;
                    }
                } else {
                    return parseFloat(value);
                }
            });
        });
        dataTable.setData(values);
    } else {
        const seriesNames = {};
        let seriesNumber = 1;
        const seriesColumnName = columnNames[settings.seriesColumn];
        data.forEach(row => {
            if (!seriesNames[row[seriesColumnName]]) {
                seriesNames[row[seriesColumnName]] = seriesNumber++;
            }
        });

        Object.keys(seriesNames).forEach(seriesName => {
            dataTable.addColumn(ColumnType.NUMBER, seriesName);
        });

        const valueMap = {};
        const mainAxisName = columnNames[settings.mainAxis];
        const valueColumnName = columnNames[settings.valueColumn];
        data.forEach(row => {
            const xValue = row[mainAxisName];
            if (!valueMap[xValue]) {
                valueMap[xValue] = [xValue];
            }
            const seriesNumber = seriesNames[row[seriesColumnName]];
            valueMap[xValue][seriesNumber] = parseFloat(row[valueColumnName]);
        });

        const values = Object.values(valueMap);
        dataTable.setData(values);
    }

    chart.draw(dataTable, plotSettings);
    return chart;
}

function drawChart() {
    currentSettings.width = document.getElementById('resizer').offsetWidth - 20;
    currentSettings.height = document.getElementById('resizer').offsetHeight - 20;

    if (currentChart !== null) {
        currentChart.destroy();
    }

    const columnNames = Array.from(document.querySelectorAll('select[name="chartXAxis"] option')).map(option => option.textContent);
    try {
        currentChart = PMA_queryChart(chart_data, columnNames, currentSettings);
        if (currentChart != null) {
            document.getElementById('saveChart').href = currentChart.toImageString();
        }
    } catch (err) {
        PMA_ajaxShowMessage(err.message, false);
    }
}

function getSelectedSeries() {
    return Array.from(document.querySelector('select[name="chartSeries"]').selectedOptions).map(option => parseInt(option.value, 10));
}

function onXAxisChange() {
    const xAxisSelect = document.querySelector('select[name="chartXAxis"]');
    currentSettings.mainAxis = parseInt(xAxisSelect.value, 10);
    const spanTimeline = document.querySelector('span.span_timeline');
    const spanScatter = document.querySelector('span.span_scatter');

    if (dateTimeCols.includes(currentSettings.mainAxis)) {
        spanTimeline.style.display = 'inline';
    } else {
        spanTimeline.style.display = 'none';
        if (currentSettings.type === 'timeline') {
            document.getElementById('radio_line').checked = true;
            currentSettings.type = 'line';
        }
    }

    if (numericCols.includes(currentSettings.mainAxis)) {
        spanScatter.style.display = 'inline';
    } else {
        spanScatter.style.display = 'none';
        if (currentSettings.type === 'scatter') {
            document.getElementById('radio_line').checked = true;
            currentSettings.type = 'line';
        }
    }

    const xaxis_title = xAxisSelect.options[xAxisSelect.selectedIndex].text;
    document.querySelector('input[name="xaxis_label"]').value = xaxis_title;
    currentSettings.xaxisLabel = xaxis_title;
}

function onDataSeriesChange() {
    const seriesSelect = document.querySelector('select[name="chartSeries"]');
    currentSettings.selectedSeries = getSelectedSeries();
    let yaxis_title;
    const spanPie = document.querySelector('span.span_pie');

    if (currentSettings.selectedSeries.length === 1) {
        spanPie.style.display = 'inline';
        yaxis_title = seriesSelect.options[seriesSelect.selectedIndex].text;
    } else {
        spanPie.style.display = 'none';
        if (currentSettings.type === 'pie') {
            document.getElementById('radio_line').checked = true;
            currentSettings.type = 'line';
        }
        yaxis_title = PMA_messages.strYValues;
    }
    document.querySelector('input[name="yaxis_label"]').value = yaxis_title;
    currentSettings.yaxisLabel = yaxis_title;
}

AJAX.registerTeardown('tbl_chart.js', function () {
    document.querySelectorAll('input[name="chartType"]').forEach(el => el.removeEventListener('click', null));
    document.querySelector('input[name="barStacked"]').removeEventListener('click', null);
    document.querySelector('input[name="chkAlternative"]').removeEventListener('click', null);
    const chartTitle = document.querySelector('input[name="chartTitle"]');
    chartTitle.removeEventListener('focus', null);
    chartTitle.removeEventListener('keyup', null);
    chartTitle.removeEventListener('blur', null);
    document.querySelector('select[name="chartXAxis"]').removeEventListener('change', null);
    document.querySelector('select[name="chartSeries"]').removeEventListener('change', null);
    document.querySelector('select[name="chartSeriesColumn"]').removeEventListener('change', null);
    document.querySelector('select[name="chartValueColumn"]').removeEventListener('change', null);
    document.querySelector('input[name="xaxis_label"]').removeEventListener('keyup', null);
    document.querySelector('input[name="yaxis_label"]').removeEventListener('keyup', null);
    document.getElementById('resizer').removeEventListener('resizestop', null);
    document.getElementById('tblchartform').removeEventListener('submit', null);
});

AJAX.registerOnload('tbl_chart.js', function () {
    document.getElementById('resizer').addEventListener('resizestop', function (event) {
        const querychart = document.getElementById('querychart');
        querychart.style.height = (this.offsetHeight * 0.96) + 'px';
        querychart.style.width = (this.offsetWidth * 0.96) + 'px';
        if (currentChart !== null) {
            currentChart.redraw({
                resetAxes: true
            });
        }
    });

    document.querySelectorAll('input[name="chartType"]').forEach(el => {
        el.addEventListener('click', function () {
            const type = currentSettings.type = this.value;
            const spanBarStacked = document.querySelector('span.barStacked');
            if (type === 'bar' || type === 'column' || type === 'area') {
                spanBarStacked.style.display = 'inline';
            } else {
                document.querySelector('input[name="barStacked"]').checked = false;
                Object.assign(currentSettings, {stackSeries: false});
                spanBarStacked.style.display = 'none';
            }
            drawChart();
        });
    });

    document.querySelector('input[name="chkAlternative"]').addEventListener('click', function () {
        const seriesColumn = document.querySelector('select[name="chartSeriesColumn"]');
        const valueColumn = document.querySelector('select[name="chartValueColumn"]');
        const chartSeries = document.querySelector('select[name="chartSeries"]');
        if (this.checked) {
            seriesColumn.disabled = false;
            valueColumn.disabled = false;
            chartSeries.disabled = true;
            currentSettings.seriesColumn = parseInt(seriesColumn.value, 10);
            currentSettings.valueColumn = parseInt(valueColumn.value, 10);
        } else {
            seriesColumn.disabled = true;
            valueColumn.disabled = true;
            chartSeries.disabled = false;
            currentSettings.seriesColumn = null;
            currentSettings.valueColumn = null;
        }
        drawChart();
    });

    document.querySelector('input[name="barStacked"]').addEventListener('click', function () {
        Object.assign(currentSettings, {stackSeries: this.checked});
        drawChart();
    });

    const chartTitle = document.querySelector('input[name="chartTitle"]');
    chartTitle.addEventListener('focus', function () {
        temp_chart_title = this.value;
    });
    chartTitle.addEventListener('keyup', function () {
        currentSettings.title = this.value;
        drawChart();
    });
    chartTitle.addEventListener('blur', function () {
        if (this.value !== temp_chart_title) {
            drawChart();
        }
    });

    document.querySelector('select[name="chartXAxis"]').addEventListener('change', function () {
        onXAxisChange();
        drawChart();
    });

    document.querySelector('select[name="chartSeries"]').addEventListener('change', function () {
        onDataSeriesChange();
        drawChart();
    });

    document.querySelector('select[name="chartSeriesColumn"]').addEventListener('change', function () {
        currentSettings.seriesColumn = parseInt(this.value, 10);
        drawChart();
    });

    document.querySelector('select[name="chartValueColumn"]').addEventListener('change', function () {
        currentSettings.valueColumn = parseInt(this.value, 10);
        drawChart();
    });

    document.querySelector('input[name="xaxis_label"]').addEventListener('keyup', function () {
        currentSettings.xaxisLabel = this.value;
        drawChart();
    });

    document.querySelector('input[name="yaxis_label"]').addEventListener('keyup', function () {
        currentSettings.yaxisLabel = this.value;
        drawChart();
    });

    document.getElementById('tblchartform').addEventListener('submit', function (event) {
        event.preventDefault();

        if (codemirror_editor) {
            this.elements.sql_query.value = codemirror_editor.getValue();
        }
        if (!checkSqlQuery(this)) {
            return false;
        }

        const msgbox = PMA_ajaxShowMessage();
        PMA_prepareForAjaxRequest(this);
        fetch(this.action, {
            method: 'POST',
            body: new FormData(this),
            headers: {
                'X-Requested-With': 'XMLHttpRequest'
            }
        })
        .then(response => response.json())
        .then(data => {
            if (data.success === true && data.chartData) {
                chart_data = JSON.parse(data.chartData);
                drawChart();
                PMA_ajaxRemoveMessage(msgbox);
            } else {
                PMA_ajaxShowMessage(data.error, false);
            }
        })
        .catch(error => {
            console.error('Error:', error);
            PMA_ajaxShowMessage('An error occurred while processing the request.', false);
        });
    });

    const resizer = document.getElementById('resizer');
    $(resizer).resizable({
        minHeight: 240,
        minWidth: 300
    })
    .width(document.getElementById('div_view_options').offsetWidth - 50)
    .trigger('resizestop');

    currentSettings = {
        type: 'line',
        width: resizer.offsetWidth - 20,
        height: resizer.offsetHeight - 20,
        xaxisLabel: document.querySelector('input[name="xaxis_label"]').value,
        yaxisLabel: document.querySelector('input[name="yaxis_label"]').value,
        title: document.querySelector('input[name="chartTitle"]').value,
        stackSeries: false,
        mainAxis: parseInt(document.querySelector('select[name="chartXAxis"]').value, 10),
        selectedSeries: getSelectedSeries(),
        seriesColumn: null
    };

    document.querySelector('input[name="dateTimeCols"]').value.split(' ').forEach(v => {
        dateTimeCols.push(parseInt(v, 10));
    });

    document.querySelector('input[name="numericCols"]').value.split(' ').forEach(v => {
        numericCols.push(parseInt(v, 10));
    });

    onXAxisChange();
    onDataSeriesChange();

    document.getElementById("tblchartform").dispatchEvent(new Event('submit'));
});
