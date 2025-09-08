#pragma once
#include "Candlestick.h"

namespace CppCLRWinFormsProject
{
    using namespace System;
    using namespace System::IO;
    using namespace System::ComponentModel;
    using namespace System::Collections::Generic;
    using namespace System::Windows::Forms;
    using namespace System::Drawing;
    using namespace System::Windows::Forms::DataVisualization::Charting;

    // A structure to store wave information between peaks and valleys
    public ref struct WaveInfo
    {
        DateTime StartDate;      // Starting date of the wave
        DateTime EndDate;        // Ending date of the wave
        int StartIndex;          // Index of the starting candlestick
        int EndIndex;            // Index of the ending candlestick
        bool IsUpWave;           // True if wave goes up (valley to peak), false if down (peak to valley)
    };

    // Main form class for stock visualization and wave analysis
    public ref class Form_StockViewer : public System::Windows::Forms::Form
    {
    private:
        // Member variables for storing stock data and UI elements
        List<Candlestick^>^ candlesticks;    // Collection of candlestick data points
        String^ stockFilePath;               // Path to the stock data file (optional, for reference)
        Chart^ chart_viewer;                 // Chart control for displaying the stock data

        // UI Controls
        TrackBar^ trackBar_margin;           // TrackBar to adjust the margin for peak/valley detection
        ComboBox^ comboBox_upWaves;          // ComboBox to select and display upward waves
        ComboBox^ comboBox_downWaves;        // ComboBox to select and display downward waves
        Button^ button_refresh;              // Button to refresh/recalculate peaks & valleys

        // Data for analysis
        List<int>^ peakIndices;              // Indices of detected peaks
        List<int>^ valleyIndices;            // Indices of detected valleys
        List<WaveInfo^>^ upWaves;            // Collection of upward waves
        List<WaveInfo^>^ downWaves;          // Collection of downward waves

    public:
        // Constructor: initializes the form with candlestick data and file path
        Form_StockViewer(List<Candlestick^>^ data, String^ filePath)
        {
            candlesticks = data;             // Store the candlestick data
            stockFilePath = filePath;        // Store the file path
            InitializeComponent();           // Initialize UI components
            DisplayChart();                  // Display the data in the chart
        }

    protected:
        // Destructor: clean up components
        ~Form_StockViewer()
        {
            if (components) { delete components; }
        }

    private:
        // Helper method to compare pivots (peaks/valleys) by their index for sorting
        int ComparePivotsByIndex(Tuple<int, bool>^ a, Tuple<int, bool>^ b)
        {
            return a->Item1.CompareTo(b->Item1);
        }

    private:
        System::ComponentModel::Container^ components;  // Container for UI components

        // Initialize and set up the form's UI components
        void InitializeComponent(void)
        {
            this->Text = L"Stock Viewer";                // Set form title
            this->Size = System::Drawing::Size(1000, 600); // Set form size

            // Create and configure the chart control
            this->chart_viewer = gcnew Chart();
            this->chart_viewer->Name = L"chart_viewer";
            this->chart_viewer->Location = Point(200, 20);
            this->chart_viewer->Size = Drawing::Size(780, 550);

            // Remove default legend for cleaner look
            this->chart_viewer->Legends->Clear();

            // Create chart areas for OHLC (candlesticks) and volume
            ChartArea^ caOhlc = gcnew ChartArea("ChartArea_OHLC");
            ChartArea^ caVol = gcnew ChartArea("ChartArea_Volume");
            caVol->AlignWithChartArea = "ChartArea_OHLC";    // Align volume chart with OHLC chart
            this->chart_viewer->ChartAreas->Add(caOhlc);
            this->chart_viewer->ChartAreas->Add(caVol);

            // Create series for OHLC data (candlesticks)
            Series^ sOhlc = gcnew Series("Series_OHLC");
            sOhlc->ChartType = SeriesChartType::Candlestick;  // Use candlestick chart type
            sOhlc->ChartArea = "ChartArea_OHLC";
            sOhlc->CustomProperties = "PriceDownColor=Red, PriceUpColor=Lime";  // Set colors for up/down candles
            sOhlc->IsXValueIndexed = true;    // Treat X values as indices (no weekend gaps)
            sOhlc->XValueType = ChartValueType::DateTime;
            sOhlc->YValuesPerPoint = 4;       // 4 values per point: High, Low, Open, Close

            // Create series for volume data
            Series^ sVol = gcnew Series("Series_Volume");
            sVol->ChartType = SeriesChartType::Column;  // Use column chart for volume
            sVol->ChartArea = "ChartArea_Volume";
            sVol->IsXValueIndexed = true;
            sVol->XValueType = ChartValueType::DateTime;

            // Add series to chart
            this->chart_viewer->Series->Add(sOhlc);
            this->chart_viewer->Series->Add(sVol);

            // Create and configure the margin trackbar
            this->trackBar_margin = gcnew TrackBar();
            this->trackBar_margin->Name = L"trackBar_margin";
            this->trackBar_margin->Minimum = 1;    // Minimum margin value
            this->trackBar_margin->Maximum = 4;    // Maximum margin value
            this->trackBar_margin->Value = 1;      // Default margin value
            this->trackBar_margin->TickStyle = TickStyle::BottomRight;
            this->trackBar_margin->Location = Point(20, 50);
            this->trackBar_margin->Size = Drawing::Size(150, 45);
            this->trackBar_margin->Scroll += gcnew EventHandler(this, &Form_StockViewer::trackBar_margin_Scroll);

            // Create and configure the refresh button
            this->button_refresh = gcnew Button();
            this->button_refresh->Text = L"Refresh";
            this->button_refresh->Location = Point(20, 100);
            this->button_refresh->Click += gcnew EventHandler(this, &Form_StockViewer::button_refresh_Click);

            // Create and configure the upWaves combobox
            this->comboBox_upWaves = gcnew ComboBox();
            this->comboBox_upWaves->Name = L"comboBox_upWaves";
            this->comboBox_upWaves->Location = Point(20, 200);
            this->comboBox_upWaves->DropDownStyle = ComboBoxStyle::DropDownList;  // Read-only dropdown
            this->comboBox_upWaves->SelectedIndexChanged += gcnew EventHandler(this, &Form_StockViewer::comboBox_upWaves_SelectedIndexChanged);

            // Create and configure the downWaves combobox
            this->comboBox_downWaves = gcnew ComboBox();
            this->comboBox_downWaves->Name = L"comboBox_downWaves";
            this->comboBox_downWaves->Location = Point(20, 250);
            this->comboBox_downWaves->DropDownStyle = ComboBoxStyle::DropDownList;  // Read-only dropdown
            this->comboBox_downWaves->SelectedIndexChanged += gcnew EventHandler(this, &Form_StockViewer::comboBox_downWaves_SelectedIndexChanged);

            // Add all controls to the form
            this->Controls->Add(this->chart_viewer);
            this->Controls->Add(this->trackBar_margin);
            this->Controls->Add(this->button_refresh);
            this->Controls->Add(this->comboBox_upWaves);
            this->Controls->Add(this->comboBox_downWaves);
        }

        // ==============================================
        // 1) Display raw candlestick data in chart
        // ==============================================
    private:
        // Display the candlestick data in the chart and run analysis
        void DisplayChart()
        {
            // Clear existing data points and annotations
            chart_viewer->Series["Series_OHLC"]->Points->Clear();
            chart_viewer->Series["Series_Volume"]->Points->Clear();
            chart_viewer->Annotations->Clear();

            // Populate the chart with candlestick data
            for each (Candlestick ^ c in candlesticks)
            {
                // Add OHLC data point (High, Low, Open, Close)
                int idx = chart_viewer->Series["Series_OHLC"]->Points->AddXY(c->Date.ToOADate(),
                    c->High, c->Low, c->Open, c->Close);

                // Add volume data point
                chart_viewer->Series["Series_Volume"]->Points->AddXY(c->Date.ToOADate(), c->Volume);
            }

            // Normalize the Y-axis scale
            NormalizeChart();

            // Detect peaks and valleys using the current margin setting
            DetectPeaksAndValleys(trackBar_margin->Value);

            // Find waves based on the detected peaks and valleys
            FindWaves();
        }

        // ==============================================
        // 2) Normalize chart's Y-axis
        // ==============================================
        // Scale the Y-axis to fit the data with a small margin
        void NormalizeChart()
        {
            auto s = chart_viewer->Series["Series_OHLC"];
            if (s->Points->Count == 0) return;  // No data to normalize

            // Find the minimum low and maximum high values
            double minLow = Double::MaxValue;
            double maxHigh = Double::MinValue;

            for each (DataPoint ^ dp in s->Points)
            {
                double high = dp->YValues[0];
                double low = dp->YValues[1];
                if (low < minLow) minLow = low;
                if (high > maxHigh) maxHigh = high;
            }

            // Add a 2% margin above and below the data range
            double margin = 0.02 * (maxHigh - minLow);
            chart_viewer->ChartAreas["ChartArea_OHLC"]->AxisY->Minimum = minLow - margin;
            chart_viewer->ChartAreas["ChartArea_OHLC"]->AxisY->Maximum = maxHigh + margin;
        }

        // ==============================================
        // 3) Detect Peaks & Valleys with given margin
        //    Place color-coded Annotations
        // ==============================================
        // Identify peaks and valleys in the chart using the specified margin
        void DetectPeaksAndValleys(int margin)
        {
            // Initialize lists to store peak and valley indices
            peakIndices = gcnew List<int>();
            valleyIndices = gcnew List<int>();

            auto s = chart_viewer->Series["Series_OHLC"];
            int count = s->Points->Count;

            // Need at least 2*margin+1 points for detection
            if (count < 2 * margin + 1) return;  // Not enough data

            // Identify peaks
            // A peak is a point where the high is higher than all points within the margin distance
            for (int i = margin; i < count - margin; i++)
            {
                double thisHigh = s->Points[i]->YValues[0];  // Current high value
                bool isPeak = true;

                // Compare with margin bars to the left and right
                for (int m = i - margin; m <= i + margin; m++)
                {
                    if (m == i) continue;  // Skip comparison with itself
                    double compareHigh = s->Points[m]->YValues[0];
                    if (compareHigh >= thisHigh)
                    {
                        isPeak = false;
                        break;
                    }
                }

                if (isPeak)
                {
                    // If this is a peak, add to peak list and annotate it
                    peakIndices->Add(i);
                    // Place a red annotation at the peak
                    AddAnnotation(i, thisHigh, "Peak", Color::Red);
                }
            }

            // Identify valleys
            // A valley is a point where the low is lower than all points within the margin distance
            for (int i = margin; i < count - margin; i++)
            {
                double thisLow = s->Points[i]->YValues[1];  // Current low value
                bool isValley = true;

                // Compare with margin bars to the left and right
                for (int m = i - margin; m <= i + margin; m++)
                {
                    if (m == i) continue;  // Skip comparison with itself
                    double compareLow = s->Points[m]->YValues[1];
                    if (compareLow <= thisLow)
                    {
                        isValley = false;
                        break;
                    }
                }

                if (isValley)
                {
                    // If this is a valley, add to valley list and annotate it
                    valleyIndices->Add(i);
                    // Place a green annotation at the valley
                    AddAnnotation(i, thisLow, "Valley", Color::Green);
                }
            }
        }

        // Helper method to add a text annotation at a specific point in the chart
        void AddAnnotation(int pointIndex, double price, String^ label, Color color)
        {
            TextAnnotation^ annotation = gcnew TextAnnotation();
            annotation->Text = label;
            annotation->ForeColor = color;
            // Anchor the annotation to the data point
            annotation->AnchorDataPoint = chart_viewer->Series["Series_OHLC"]->Points[pointIndex];
            // Shift it slightly above (for peaks) or below (for valleys)
            annotation->AnchorOffsetY = (label == "Peak") ? -15 : 15;
            chart_viewer->Annotations->Add(annotation);
        }

        // ==============================================
        // 4) Construct Waves from the identified peaks & valleys
        //    Populate ComboBoxes
        // ==============================================
        // Find waves based on the detected peaks and valleys
        void FindWaves()
        {
            // Initialize lists to store up and down waves
            upWaves = gcnew List<WaveInfo^>();
            downWaves = gcnew List<WaveInfo^>();

            // Combine all pivot indices (peaks and valleys)
            List<Tuple<int, bool>^>^ pivots = gcnew List<Tuple<int, bool>^>();
            // bool = true if peak, false if valley

            // Add peaks with true flag
            for each (int i in peakIndices)
                pivots->Add(gcnew Tuple<int, bool>(i, true));

            // Add valleys with false flag
            for each (int i in valleyIndices)
                pivots->Add(gcnew Tuple<int, bool>(i, false));

            // Sort pivots by index for chronological order
            pivots->Sort(gcnew Comparison<Tuple<int, bool>^>(this, &Form_StockViewer::ComparePivotsByIndex));

            // Walk through the sorted pivots
            // A wave goes from valley -> peak (Up) or peak -> valley (Down)
            for (int i = 0; i < pivots->Count - 1; i++)
            {
                int idx1 = pivots[i]->Item1;        // First pivot index
                bool isPeak1 = pivots[i]->Item2;    // Is first pivot a peak?

                int idx2 = pivots[i + 1]->Item1;    // Second pivot index
                bool isPeak2 = pivots[i + 1]->Item2;// Is second pivot a peak?

                // We define a wave if the pivots differ (peak to valley or valley to peak)
                if (isPeak1 != isPeak2)
                {
                    // Create a new wave
                    WaveInfo^ w = gcnew WaveInfo();
                    w->StartIndex = idx1;
                    w->EndIndex = idx2;
                    w->StartDate = GetDateFromIndex(idx1);
                    w->EndDate = GetDateFromIndex(idx2);
                    // If first pivot is a valley => up wave (valley to peak)
                    // If first pivot is a peak => down wave (peak to valley)
                    w->IsUpWave = (isPeak1 == false);

                    // Add to appropriate list
                    if (w->IsUpWave)
                        upWaves->Add(w);
                    else
                        downWaves->Add(w);
                }
            }

            // Populate the upWaves comboBox
            comboBox_upWaves->Items->Clear();
            for each (WaveInfo ^ w in upWaves)
            {
                comboBox_upWaves->Items->Add(
                    w->StartDate.ToShortDateString() + " - " + w->EndDate.ToShortDateString());
            }

            // Populate the downWaves comboBox
            comboBox_downWaves->Items->Clear();
            for each (WaveInfo ^ w in downWaves)
            {
                comboBox_downWaves->Items->Add(
                    w->StartDate.ToShortDateString() + " - " + w->EndDate.ToShortDateString());
            }
        }

        // Helper method to get a date from a candlestick index
        DateTime GetDateFromIndex(int i)
        {
            // The date is stored in candlesticks[i]->Date
            // Check if index is valid
            if (i >= 0 && i < candlesticks->Count)
                return candlesticks[i]->Date;
            else
                return DateTime::MinValue;  // Return minimum date if index is invalid
        }

        // ==============================================
        // 5) When user selects a wave from either ComboBox,
        //    draw rectangle + diagonal line in the chart
        // ==============================================
        // Highlight a selected wave on the chart
        void HighlightWave(WaveInfo^ wave)
        {
            if (wave == nullptr) return;  // No wave to highlight

            // Clear old wave drawings (but keep peak/valley annotations)
            // Remove all non-text annotations (rectangles and lines from previous selections)
            for (int i = chart_viewer->Annotations->Count - 1; i >= 0; i--)
            {
                TextAnnotation^ ta = dynamic_cast<TextAnnotation^>(chart_viewer->Annotations[i]);
                if (ta == nullptr)
                {
                    // If not a text annotation, remove it
                    chart_viewer->Annotations->RemoveAt(i);
                }
            }

            // Find the price range for the wave
            // We want the rectangle to cover from the lowest low to the highest high in the range
            double minPrice = Double::MaxValue;
            double maxPrice = Double::MinValue;
            int startIdx = Math::Min(wave->StartIndex, wave->EndIndex);
            int endIdx = Math::Max(wave->StartIndex, wave->EndIndex);

            auto s = chart_viewer->Series["Series_OHLC"];

            // Find min/max prices within the wave range
            for (int i = startIdx; i <= endIdx; i++)
            {
                double hi = s->Points[i]->YValues[0]; // high
                double lo = s->Points[i]->YValues[1]; // low
                if (hi > maxPrice) maxPrice = hi;
                if (lo < minPrice) minPrice = lo;
            }

            // Draw rectangle annotation around the wave
            RectangleAnnotation^ rect = gcnew RectangleAnnotation();
            rect->AxisX = chart_viewer->ChartAreas["ChartArea_OHLC"]->AxisX;
            rect->AxisY = chart_viewer->ChartAreas["ChartArea_OHLC"]->AxisY;

            // Set rectangle position and size
            rect->X = startIdx;  // X = point index since IsXValueIndexed is true
            rect->Y = maxPrice;
            rect->Width = endIdx - startIdx;
            rect->Height = minPrice - maxPrice; // negative => draws downward
            rect->LineDashStyle = ChartDashStyle::Solid;
            rect->LineWidth = 2;
            // Green for up waves, red for down waves
            rect->LineColor = (wave->IsUpWave) ? Color::Green : Color::Red;

            rect->BackColor = Color::Transparent;  // Transparent background
            chart_viewer->Annotations->Add(rect);

            // Draw diagonal line from start to end pivot
            // For up wave: start at valley (low), end at peak (high)
            // For down wave: start at peak (high), end at valley (low)
            double startPrice = (wave->IsUpWave) ? s->Points[startIdx]->YValues[1]  // Low for up wave
                : s->Points[startIdx]->YValues[0];                                  // High for down wave
            double endPrice = (wave->IsUpWave) ? s->Points[endIdx]->YValues[0]      // High for up wave
                : s->Points[endIdx]->YValues[1];                                    // Low for down wave

            // Create and configure the line annotation
            LineAnnotation^ diag = gcnew LineAnnotation();
            diag->AxisX = chart_viewer->ChartAreas["ChartArea_OHLC"]->AxisX;
            diag->AxisY = chart_viewer->ChartAreas["ChartArea_OHLC"]->AxisY;
            diag->X = startIdx;
            diag->Y = startPrice;
            diag->Width = endIdx - startIdx;
            diag->Height = endPrice - startPrice;
            diag->LineWidth = 2;
            // Green for up waves, red for down waves
            diag->LineColor = (wave->IsUpWave) ? Color::Green : Color::Red;
            chart_viewer->Annotations->Add(diag);
        }

        // ================== EVENT HANDLERS ======================
    private:
        // Event handler for refresh button click
        void button_refresh_Click(System::Object^ sender, System::EventArgs^ e)
        {
            // Re-run the detection and display logic using the updated margin
            DisplayChart();
        }

        // Event handler for margin trackbar scroll
        void trackBar_margin_Scroll(System::Object^ sender, System::EventArgs^ e)
        {
            // Immediately refresh the display when margin changes
            DisplayChart();
        }

        // Event handler for selecting an up wave in the combobox
        void comboBox_upWaves_SelectedIndexChanged(System::Object^ sender, System::EventArgs^ e)
        {
            int idx = comboBox_upWaves->SelectedIndex;
            // Check if selection is valid
            if (idx >= 0 && idx < upWaves->Count)
            {
                // Highlight the selected wave
                HighlightWave(upWaves[idx]);
            }
        }

        // Event handler for selecting a down wave in the combobox
        void comboBox_downWaves_SelectedIndexChanged(System::Object^ sender, System::EventArgs^ e)
        {
            int idx = comboBox_downWaves->SelectedIndex;
            // Check if selection is valid
            if (idx >= 0 && idx < downWaves->Count)
            {
                // Highlight the selected wave
                HighlightWave(downWaves[idx]);
            }
        }
    };
}