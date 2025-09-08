#pragma once
#include "Candlestick.h"
#include "Form_StockViewer.h"

namespace CppCLRWinFormsProject
{
    using namespace System;
    using namespace System::IO;
    using namespace System::ComponentModel;
    using namespace System::Collections::Generic;
    using namespace System::Windows::Forms;
    using namespace System::Data;
    using namespace System::Drawing;
    using namespace System::Windows::Forms::DataVisualization::Charting;

    /**
     * Form_StockPicker - Main form for stock data visualization and technical analysis
     *
     * This class provides a UI for loading stock data from CSV files, visualizing it with
     * candlestick charts, and performing technical analysis by identifying peaks, valleys,
     * and wave patterns.
     */
    public ref class Form_StockPicker : public System::Windows::Forms::Form
    {
    private:
        // ---------- EXISTING FIELDS ----------
        Dictionary<String^, List<Candlestick^>^>^ stockDataCache;  // Cache of stock data by file path
        Chart^ chart_main;                  // Main chart control for displaying OHLC and volume data
        Button^ button_loadData;            // Button to trigger file loading dialog
        OpenFileDialog^ openFileDialog_stocks;  // Dialog for selecting CSV files
        DateTimePicker^ dateTimePicker_start;   // Date picker for start date filtering
        DateTimePicker^ dateTimePicker_end;     // Date picker for end date filtering
        Button^ button_refresh;             // Button to refresh the chart with new settings

        // ---------- NEW FIELDS ----------
        TrackBar^ trackBar_margin;          // TrackBar to adjust sensitivity of peak/valley detection
        ComboBox^ comboBox_upWaves;         // ComboBox to select and display upward price waves
        ComboBox^ comboBox_downWaves;       // ComboBox to select and display downward price waves

        // Keep track of peak and valley indices
        List<int>^ peakIndices;             // Stores indices of detected peaks in the chart data
        List<int>^ valleyIndices;           // Stores indices of detected valleys in the chart data
        // Keep track of up/down waves
        List<WaveInfo^>^ upWaves;           // List of upward price waves (valley to peak)
        List<WaveInfo^>^ downWaves;         // List of downward price waves (peak to valley)

    public:
        /**
         * Constructor - Initializes the form and creates an empty stock data cache
         */
        Form_StockPicker(void)
        {
            InitializeComponent();
            stockDataCache = gcnew Dictionary<String^, List<Candlestick^>^>();
        }

    protected:
        /**
         * Destructor - Cleans up components when the form is closed
         */
        ~Form_StockPicker()
        {
            if (components)
            {
                delete components;
            }
        }

    private:
        System::ComponentModel::Container^ components;  // Container for UI components

        /**
         * InitializeComponent - Sets up all UI controls, their properties, and event handlers
         * Creates the layout of the form including chart areas, series, and new analysis controls
         */
        void InitializeComponent(void)
        {
            this->button_loadData = gcnew Button();
            this->openFileDialog_stocks = gcnew OpenFileDialog();
            this->dateTimePicker_start = gcnew DateTimePicker();
            this->dateTimePicker_end = gcnew DateTimePicker();
            this->button_refresh = gcnew Button();
            this->chart_main = gcnew Chart();

            // ---- NEW CONTROLS ----
            this->trackBar_margin = gcnew TrackBar();        // Control for peak/valley sensitivity
            this->comboBox_upWaves = gcnew ComboBox();       // Lists detected upward waves
            this->comboBox_downWaves = gcnew ComboBox();     // Lists detected downward waves

            // 
            // Form_StockPicker - Main form setup
            // 
            this->SuspendLayout();  // Suspend layout to improve rendering performance during setup
            this->Name = L"Form_StockPicker";
            this->Text = L"Stock Picker";
            this->ClientSize = System::Drawing::Size(1100, 600);

            // button_loadData - Button to initiate CSV file selection
            this->button_loadData->Name = L"button_loadData";
            this->button_loadData->Text = L"Load Stock CSV";
            this->button_loadData->Location = System::Drawing::Point(20, 20);
            this->button_loadData->Size = System::Drawing::Size(120, 30);
            this->button_loadData->Click += gcnew EventHandler(this, &Form_StockPicker::button_loadData_Click);

            // openFileDialog_stocks - File dialog configuration for CSV selection
            this->openFileDialog_stocks->Multiselect = true;  // Allow selecting multiple files
            this->openFileDialog_stocks->Filter = "CSV Files|*.csv";  // Only show CSV files
            this->openFileDialog_stocks->FileOk += gcnew System::ComponentModel::CancelEventHandler(
                this, &Form_StockPicker::openFileDialog_stocks_FileOk);

            // dateTimePicker_start - For selecting start date of analysis period
            this->dateTimePicker_start->Name = L"dateTimePicker_start";
            this->dateTimePicker_start->Location = System::Drawing::Point(20, 70);
            this->dateTimePicker_start->Size = System::Drawing::Size(180, 20);
            this->dateTimePicker_start->Value = DateTime(2020, 1, 1);  // Default to Jan 2020

            // dateTimePicker_end - For selecting end date of analysis period
            this->dateTimePicker_end->Name = L"dateTimePicker_end";
            this->dateTimePicker_end->Location = System::Drawing::Point(20, 110);
            this->dateTimePicker_end->Size = System::Drawing::Size(180, 20);
            this->dateTimePicker_end->Value = DateTime::Now;  // Default to current date

            // button_refresh - Button to refresh chart with current settings
            this->button_refresh->Name = L"button_refresh";
            this->button_refresh->Text = L"Refresh Main Chart";
            this->button_refresh->Location = System::Drawing::Point(20, 150);
            this->button_refresh->Size = System::Drawing::Size(120, 30);
            this->button_refresh->Click += gcnew EventHandler(this, &Form_StockPicker::button_refresh_Click);

            // chart_main - Main chart for displaying stock data
            this->chart_main->Name = L"chart_main";
            this->chart_main->Location = System::Drawing::Point(250, 20);
            this->chart_main->Size = System::Drawing::Size(830, 550);

            // Create ChartAreas and Series:
            ChartArea^ caOHLC = gcnew ChartArea("ChartArea_OHLC");  // Area for price candlesticks
            ChartArea^ caVolume = gcnew ChartArea("ChartArea_Volume");  // Area for volume histogram
            caVolume->AlignWithChartArea = "ChartArea_OHLC";  // Align volume area with price area for x-axis

            this->chart_main->ChartAreas->Add(caOHLC);
            this->chart_main->ChartAreas->Add(caVolume);

            // Remove the legend - not needed for OHLC and volume charting
            this->chart_main->Legends->Clear();

            // Configure OHLC (candlestick) series
            Series^ seriesOHLC = gcnew Series("Series_OHLC");
            seriesOHLC->ChartType = SeriesChartType::Candlestick;  // Display as candlesticks
            seriesOHLC->ChartArea = "ChartArea_OHLC";
            seriesOHLC->CustomProperties = "PriceDownColor=Red, PriceUpColor=Lime";  // Red for down, green for up
            seriesOHLC->XValueType = ChartValueType::DateTime;  // X-axis is date
            seriesOHLC->YValuesPerPoint = 4;  // Need 4 values for OHLC
            seriesOHLC->IsXValueIndexed = true;  // Prevents weekend gaps in display

            // Configure Volume series
            Series^ seriesVolume = gcnew Series("Series_Volume");
            seriesVolume->ChartType = SeriesChartType::Column;  // Display as histogram
            seriesVolume->ChartArea = "ChartArea_Volume";
            seriesVolume->XValueType = ChartValueType::DateTime;
            seriesVolume->IsXValueIndexed = true;  // Match x-axis with OHLC

            this->chart_main->Series->Add(seriesOHLC);
            this->chart_main->Series->Add(seriesVolume);

            // ----- trackBar_margin ----- Controls sensitivity of peak/valley detection
            this->trackBar_margin->Name = L"trackBar_margin";
            this->trackBar_margin->Minimum = 1;  // Minimum lookback/lookahead bars
            this->trackBar_margin->Maximum = 4;  // Maximum lookback/lookahead bars
            this->trackBar_margin->Value = 1;    // Default setting
            this->trackBar_margin->TickStyle = TickStyle::BottomRight;
            this->trackBar_margin->Location = System::Drawing::Point(20, 210);
            this->trackBar_margin->Size = System::Drawing::Size(150, 45);
            // Attach scroll event to automatically recalculate on change
            this->trackBar_margin->Scroll += gcnew EventHandler(this, &Form_StockPicker::trackBar_margin_Scroll);

            // ----- comboBox_upWaves ----- For selecting upward waves to highlight
            this->comboBox_upWaves->Name = L"comboBox_upWaves";
            this->comboBox_upWaves->Location = System::Drawing::Point(20, 270);
            this->comboBox_upWaves->Size = System::Drawing::Size(200, 24);
            this->comboBox_upWaves->DropDownStyle = ComboBoxStyle::DropDownList;  // Only allow selection, not editing
            this->comboBox_upWaves->SelectedIndexChanged +=
                gcnew EventHandler(this, &Form_StockPicker::comboBox_upWaves_SelectedIndexChanged);

            // ----- comboBox_downWaves ----- For selecting downward waves to highlight
            this->comboBox_downWaves->Name = L"comboBox_downWaves";
            this->comboBox_downWaves->Location = System::Drawing::Point(20, 310);
            this->comboBox_downWaves->Size = System::Drawing::Size(200, 24);
            this->comboBox_downWaves->DropDownStyle = ComboBoxStyle::DropDownList;  // Only allow selection, not editing
            this->comboBox_downWaves->SelectedIndexChanged +=
                gcnew EventHandler(this, &Form_StockPicker::comboBox_downWaves_SelectedIndexChanged);

            // Add all controls to the form
            this->Controls->Add(this->button_loadData);
            this->Controls->Add(this->dateTimePicker_start);
            this->Controls->Add(this->dateTimePicker_end);
            this->Controls->Add(this->button_refresh);
            this->Controls->Add(this->chart_main);
            this->Controls->Add(this->trackBar_margin);
            this->Controls->Add(this->comboBox_upWaves);
            this->Controls->Add(this->comboBox_downWaves);

            this->ResumeLayout(false);  // Resume layout updates
        }

        // =============== EVENT HANDLERS & METHODS =================

    private:
        /**
         * Button click handler for "Load Stock CSV"
         * Opens file dialog for the user to select CSV files
         */
        void button_loadData_Click(System::Object^ sender, System::EventArgs^ e)
        {
            openFileDialog_stocks->ShowDialog();
        }

        /**
         * Event handler after user selects files and clicks OK in file dialog
         * Loads stock data from selected CSV files and displays in charts
         */
        void openFileDialog_stocks_FileOk(System::Object^ sender, System::ComponentModel::CancelEventArgs^ e)
        {
            // The user might have selected multiple files
            array<String^>^ selectedFiles = openFileDialog_stocks->FileNames;

            for (int i = 0; i < selectedFiles->Length; i++)
            {
                String^ filePath = selectedFiles[i];
                // If not already loaded, read from CSV to avoid redundant processing
                if (!stockDataCache->ContainsKey(filePath))
                {
                    List<Candlestick^>^ data = ReadCandlestickDataFromFile(filePath);
                    stockDataCache->Add(filePath, data);
                }

                // The first stock gets displayed in *this* form (main chart)
                if (i == 0 && selectedFiles->Length == 1 && chart_main->Series["Series_OHLC"]->Points->Count == 0)
                {
                    DisplayInMainChart(stockDataCache[filePath]);
                }
                else if (i == 0 && chart_main->Series["Series_OHLC"]->Points->Count == 0)
                {
                    DisplayInMainChart(stockDataCache[filePath]);
                }
                else
                {
                    // For subsequent stocks, open a new viewer form (separate windows)
                    Form_StockViewer^ viewerForm = gcnew Form_StockViewer(stockDataCache[filePath], filePath);
                    viewerForm->Show();
                }
            }
        }

        /**
         * Reads CSV file and converts it to a list of Candlestick objects
         *
         * @param filePath Path to the CSV file containing stock data
         * @return List of Candlestick objects
         */
        List<Candlestick^>^ ReadCandlestickDataFromFile(String^ filePath)
        {
            List<Candlestick^>^ candlesticks = gcnew List<Candlestick^>();
            if (!File::Exists(filePath)) return candlesticks;  // Return empty list if file doesn't exist

            StreamReader^ sr = gcnew StreamReader(filePath);
            // Skip header row (assumes CSV has a header)
            sr->ReadLine();
            while (!sr->EndOfStream)
            {
                String^ line = sr->ReadLine();
                if (!String::IsNullOrWhiteSpace(line))
                {
                    Candlestick^ c = gcnew Candlestick(line);  // Parses CSV line into Candlestick
                    candlesticks->Add(c);
                }
            }
            sr->Close();
            // Reverse to get oldest data first (chronological order)
            candlesticks->Reverse();
            return candlesticks;
        }

        /**
         * Displays stock data in the main chart and performs analysis
         *
         * Filters by selected date range, displays OHLC and volume data,
         * normalizes the chart scale, and runs technical analysis
         *
         * @param data List of Candlesticks to display and analyze
         */
        void DisplayInMainChart(List<Candlestick^>^ data)
        {
            // Clear existing chart data and annotations
            chart_main->Series["Series_OHLC"]->Points->Clear();
            chart_main->Series["Series_Volume"]->Points->Clear();
            chart_main->Annotations->Clear();

            // Get date filter range
            DateTime start = dateTimePicker_start->Value;
            DateTime end = dateTimePicker_end->Value;

            // Add filtered data points to the chart
            for each (Candlestick ^ cs in data)
            {
                if (cs->Date >= start && cs->Date <= end)
                {
                    // Add OHLC data point (High, Low, Open, Close)
                    int idx = chart_main->Series["Series_OHLC"]->Points->AddXY(
                        cs->Date.ToOADate(), cs->High, cs->Low, cs->Open, cs->Close
                    );
                    // Add Volume data point
                    chart_main->Series["Series_Volume"]->Points->AddXY(
                        cs->Date.ToOADate(), cs->Volume
                    );
                }
            }

            // Set Y-axis scale with margin
            NormalizeMainChart();
            // Find peaks and valleys using selected margin setting
            DetectPeaksAndValleys(trackBar_margin->Value);
            // Identify price waves between peaks and valleys
            FindWaves(); // populates upWaves, downWaves
        }

        /**
         * Sets Y-axis scale with 2% margin to ensure all data is visible
         */
        void NormalizeMainChart()
        {
            Series^ s = chart_main->Series["Series_OHLC"];
            if (s->Points->Count == 0) return;  // No data to normalize

            // Find min/max prices in the displayed range
            double minLow = Double::MaxValue;
            double maxHigh = Double::MinValue;

            for (int i = 0; i < s->Points->Count; i++)
            {
                double high = s->Points[i]->YValues[0];
                double low = s->Points[i]->YValues[1];
                if (low < minLow)   minLow = low;
                if (high > maxHigh) maxHigh = high;
            }

            // Add 2% margin for visual padding
            double margin = 0.02 * (maxHigh - minLow);
            chart_main->ChartAreas["ChartArea_OHLC"]->AxisY->Minimum = minLow - margin;
            chart_main->ChartAreas["ChartArea_OHLC"]->AxisY->Maximum = maxHigh + margin;
        }

        /**
         * Detects peaks and valleys in the price data
         *
         * Uses a "margin" parameter to determine how many bars to check
         * on each side of a potential peak/valley. Higher margin values
         * will find fewer but more significant peaks/valleys.
         *
         * @param margin Number of bars to check on each side
         */
        void DetectPeaksAndValleys(int margin)
        {
            peakIndices = gcnew List<int>();
            valleyIndices = gcnew List<int>();

            Series^ s = chart_main->Series["Series_OHLC"];
            int count = s->Points->Count;
            if (count < 2 * margin + 1) return;  // Not enough data points for detection

            // Identify peaks (local high points)
            for (int i = margin; i < count - margin; i++)
            {
                double thisHigh = s->Points[i]->YValues[0];
                bool isPeak = true;
                // Check if current high is higher than all surrounding bars
                for (int m = i - margin; m <= i + margin; m++)
                {
                    if (m == i) continue;  // Skip self-comparison
                    double compareHigh = s->Points[m]->YValues[0];
                    if (compareHigh >= thisHigh)
                    {
                        isPeak = false;
                        break;
                    }
                }
                if (isPeak)
                {
                    peakIndices->Add(i);  // Store peak index
                    AddAnnotation(i, thisHigh, "Peak", Color::Red);  // Mark on chart
                }
            }

            // Identify valleys (local low points)
            for (int i = margin; i < count - margin; i++)
            {
                double thisLow = s->Points[i]->YValues[1];
                bool isValley = true;
                // Check if current low is lower than all surrounding bars
                for (int m = i - margin; m <= i + margin; m++)
                {
                    if (m == i) continue;  // Skip self-comparison
                    double compareLow = s->Points[m]->YValues[1];
                    if (compareLow <= thisLow)
                    {
                        isValley = false;
                        break;
                    }
                }
                if (isValley)
                {
                    valleyIndices->Add(i);  // Store valley index
                    AddAnnotation(i, thisLow, "Valley", Color::Green);  // Mark on chart
                }
            }
        }

        /**
         * Helper method to place a text annotation at a data point
         *
         * @param pointIndex Index of the data point to annotate
         * @param price Y-value location for the annotation
         * @param label Text to display ("Peak" or "Valley")
         * @param color Color for the annotation text
         */
        void AddAnnotation(int pointIndex, double price, String^ label, Color color)
        {
            TextAnnotation^ ann = gcnew TextAnnotation();
            ann->Text = label;
            ann->ForeColor = color;
            ann->AnchorDataPoint = chart_main->Series["Series_OHLC"]->Points[pointIndex];
            // Offset annotation above peaks, below valleys
            ann->AnchorOffsetY = (label == "Peak") ? -15 : 15;
            chart_main->Annotations->Add(ann);
        }

        // ============== WAVE DETECTION ==============
    private:
        /**
         * Identifies price waves between peaks and valleys
         *
         * A wave is defined as the price movement between a peak and valley (or vice versa).
         * Upward waves go from valley to peak, downward waves from peak to valley.
         * This method populates the wave lists and the corresponding ComboBoxes.
         */
        void FindWaves()
        {
            upWaves = gcnew List<WaveInfo^>();
            downWaves = gcnew List<WaveInfo^>();

            // Gather all pivot points (both peaks and valleys) in a single list
            List<Tuple<int, bool>^>^ pivots = gcnew List<Tuple<int, bool>^>();
            for each (int i in peakIndices)
            {
                pivots->Add(gcnew Tuple<int, bool>(i, true));  // true = peak
            }
            for each (int i in valleyIndices)
            {
                pivots->Add(gcnew Tuple<int, bool>(i, false));  // false = valley
            }

            // Sort pivot points by chart index (chronological order)
            pivots->Sort(gcnew System::Comparison<Tuple<int, bool>^>(
                &Form_StockPicker::ComparePivot
            ));

            // A wave is defined between consecutive pivots of different types
            for (int i = 0; i < pivots->Count - 1; i++)
            {
                int idx1 = pivots[i]->Item1;       // Start index
                bool isPeak1 = pivots[i]->Item2;   // Start type (peak/valley)
                int idx2 = pivots[i + 1]->Item1;   // End index
                bool isPeak2 = pivots[i + 1]->Item2; // End type (peak/valley)

                // Only create a wave if pivot types are different
                if (isPeak1 != isPeak2)
                {
                    WaveInfo^ w = gcnew WaveInfo();
                    w->StartIndex = idx1;
                    w->EndIndex = idx2;
                    w->StartDate = GetDateFromIndex(idx1);
                    w->EndDate = GetDateFromIndex(idx2);
                    // If first pivot is valley => up wave (valley to peak)
                    w->IsUpWave = (isPeak1 == false);

                    // Add to appropriate wave list
                    if (w->IsUpWave) upWaves->Add(w);
                    else downWaves->Add(w);
                }
            }

            // Populate ComboBox with upward waves (valley to peak)
            comboBox_upWaves->Items->Clear();
            for each (WaveInfo ^ w in upWaves)
            {
                comboBox_upWaves->Items->Add(
                    w->StartDate.ToShortDateString() + " - " + w->EndDate.ToShortDateString()
                );
            }

            // Populate ComboBox with downward waves (peak to valley)
            comboBox_downWaves->Items->Clear();
            for each (WaveInfo ^ w in downWaves)
            {
                comboBox_downWaves->Items->Add(
                    w->StartDate.ToShortDateString() + " - " + w->EndDate.ToShortDateString()
                );
            }
        }

        /**
         * Static comparison function for sorting pivot points by index
         *
         * @param a First pivot tuple (index, isPeak)
         * @param b Second pivot tuple (index, isPeak)
         * @return -1, 0, or 1 based on index comparison
         */
        static int ComparePivot(Tuple<int, bool>^ a, Tuple<int, bool>^ b)
        {
            return a->Item1.CompareTo(b->Item1);
        }

        /**
         * Converts chart point index to DateTime
         *
         * @param i Index of a point in the chart series
         * @return DateTime corresponding to that point
         */
        DateTime GetDateFromIndex(int i)
        {
            // "i" is the index in the chart's Series points.
            // The XValue stores OLE Automation date in the DataPoint.
            double oaDate = chart_main->Series["Series_OHLC"]->Points[i]->XValue;
            return DateTime::FromOADate(oaDate);
        }

        /**
         * Highlights a selected wave on the chart
         *
         * Draws a rectangle around the wave area and a diagonal line
         * showing the overall price movement direction.
         *
         * @param wave WaveInfo object containing wave details
         */
        void HighlightWave(WaveInfo^ wave)
        {
            if (wave == nullptr) return;

            // Remove old wave drawings (but keep peak/valley text annotations)
            for (int i = chart_main->Annotations->Count - 1; i >= 0; i--)
            {
                TextAnnotation^ txtAnn = dynamic_cast<TextAnnotation^>(chart_main->Annotations[i]);
                if (txtAnn == nullptr)  // If not a text annotation, remove it
                {
                    chart_main->Annotations->RemoveAt(i);
                }
            }

            Series^ s = chart_main->Series["Series_OHLC"];
            int startIdx = System::Math::Min(wave->StartIndex, wave->EndIndex);
            int endIdx = System::Math::Max(wave->StartIndex, wave->EndIndex);

            // Find min/max prices in the wave
            double minPrice = Double::MaxValue;
            double maxPrice = Double::MinValue;

            for (int i = startIdx; i <= endIdx; i++)
            {
                double hi = s->Points[i]->YValues[0]; // high
                double lo = s->Points[i]->YValues[1]; // low
                if (lo < minPrice) minPrice = lo;
                if (hi > maxPrice) maxPrice = hi;
            }

            // Create a rectangle annotation around the wave
            RectangleAnnotation^ rect = gcnew RectangleAnnotation();
            rect->AxisX = chart_main->ChartAreas["ChartArea_OHLC"]->AxisX;
            rect->AxisY = chart_main->ChartAreas["ChartArea_OHLC"]->AxisY;

            // Because IsXValueIndexed = true, the X coordinates = data point indices
            rect->X = (double)startIdx;
            rect->Y = maxPrice;
            rect->Width = (double)(endIdx - startIdx);
            rect->Height = (double)(minPrice - maxPrice); // negative => draws downward

            rect->LineDashStyle = ChartDashStyle::Solid;
            rect->LineWidth = 2;
            rect->LineColor = (wave->IsUpWave) ? Color::Green : Color::Red;  // Green for up, red for down
            rect->BackColor = Color::Transparent;  // Transparent fill

            chart_main->Annotations->Add(rect);

            // Draw diagonal trend line from start to end of the wave
            double startPrice = (wave->IsUpWave)
                ? s->Points[startIdx]->YValues[1] // valley->Low (start of upward wave)
                : s->Points[startIdx]->YValues[0]; // peak->High (start of downward wave)
            double endPrice = (wave->IsUpWave)
                ? s->Points[endIdx]->YValues[0]   // up wave ends at peak->High
                : s->Points[endIdx]->YValues[1];  // down wave ends at valley->Low

            LineAnnotation^ diag = gcnew LineAnnotation();
            diag->AxisX = chart_main->ChartAreas["ChartArea_OHLC"]->AxisX;
            diag->AxisY = chart_main->ChartAreas["ChartArea_OHLC"]->AxisY;
            diag->LineWidth = 2;
            diag->LineColor = (wave->IsUpWave) ? Color::Green : Color::Red;

            diag->X = (double)startIdx;
            diag->Y = startPrice;
            diag->Width = (double)(endIdx - startIdx);
            diag->Height = (double)(endPrice - startPrice);

            chart_main->Annotations->Add(diag);
        }

        // ================ BUTTON & CONTROL EVENTS ================
        /**
         * Refreshes the main chart with new date range or margin settings
         */
        void button_refresh_Click(System::Object^ sender, System::EventArgs^ e)
        {
            if (stockDataCache->Count == 0) return;  // No data to refresh

            // Just display the "first" Key from the cache
            String^ firstKey = nullptr;
            for each (String ^ key in stockDataCache->Keys)
            {
                firstKey = key;
                break;
            }
            if (firstKey != nullptr)
            {
                DisplayInMainChart(stockDataCache[firstKey]);
            }
        }

        /**
         * Event handler for trackbar scrolling (margin value changed)
         * Re-runs detection with new sensitivity setting
         */
        void trackBar_margin_Scroll(System::Object^ sender, System::EventArgs^ e)
        {
            // Re-display with updated margin
            button_refresh_Click(nullptr, nullptr);
        }

        /**
         * Event handler when user selects an upward wave from ComboBox
         * Highlights the selected wave on the chart
         */
        void comboBox_upWaves_SelectedIndexChanged(System::Object^ sender, System::EventArgs^ e)
        {
            int idx = comboBox_upWaves->SelectedIndex;
            if (idx >= 0 && idx < upWaves->Count)
            {
                HighlightWave(upWaves[idx]);
            }
        }

        /**
         * Event handler when user selects a downward wave from ComboBox
         * Highlights the selected wave on the chart
         */
        void comboBox_downWaves_SelectedIndexChanged(System::Object^ sender, System::EventArgs^ e)
        {
            int idx = comboBox_downWaves->SelectedIndex;
            if (idx >= 0 && idx < downWaves->Count)
            {
                HighlightWave(downWaves[idx]);
            }
        }
    };
}