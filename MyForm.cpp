//Shaunak Saxena
//U50185849

#include "Form_StockPicker.h"
using namespace System;
using namespace System::Windows::Forms;

[STAThread]
void main(array<String^>^ args)
{
	Application::EnableVisualStyles();
	Application::SetCompatibleTextRenderingDefault(false);
	CppCLRWinFormsProject::Form_StockPicker mainForm;
	Application::Run(% mainForm);
}