/* Copyright (c) 2002-2012 Croteam Ltd. 
This program is free software; you can redistribute it and/or modify
it under the terms of version 2 of the GNU General Public License as published by
the Free Software Foundation


This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License along
with this program; if not, write to the Free Software Foundation, Inc.,
51 Franklin Street, Fifth Floor, Boston, MA 02110-1301 USA. */

// RCon: a remote console for a dedicated server. It sends the commands typed into
// it ("rcmd <code> "<password>" <command>") and shows the log lines the server
// sends back for its code.
//   RCon <host> <port> [password]

#include <EditorKit/EdApp.h>
#include <Engine/Network/CommunicationInterface.h>
#include <Engine/Network/Network.h>
#include <Engine/Network/NetworkMessage.h>
#include <Engine/Network/MessageDispatcher.h>
#include <wx/xrc/xmlres.h>
#include <wx/timer.h>

extern void SE1Embed_RCon(void);

class CRConApp : public CEdApp {
public:
  const char *EdName(void) override { return "RCon"; }
  bool EdUsesGame(void) override { return false; }
  bool EdInit(void) override;

  ULONG ra_ulHost = 0;
  UWORD ra_uwPort = 0;
  ULONG ra_ulCode = 0;
  CTString ra_strPass;
};
ED_IMPLEMENT_APP(CRConApp, "RCon");

class CRConDlg : public wxDialog {
public:
  CRConDlg(CRConApp &app);
private:
  CRConApp &rd_app;
  wxTextCtrl *rd_pctrlLog;
  wxTextCtrl *rd_pctrlCommand;
  wxTimer rd_tmPoll;
  void OnCommand(wxCommandEvent &ev);
  void OnPoll(wxTimerEvent &ev);
};

bool CRConApp::EdInit(void)
{
  if (!EdLoadResources(SE1Embed_RCon, "RCon", "RCon.xrc")) return false;
  const std::vector<std::string> astrArgs = EdPositionals();
  if (astrArgs.size() < 2 && !ed_bSelfTest) {
    EdMessageBox("usage: RCon <host> <port> [password]", wxOK|wxICON_ERROR);
    return false;
  }
  CTString strHost = astrArgs.size() > 0 ? astrArgs[0].c_str() : "";
  if (astrArgs.size() > 1) ra_uwPort = (UWORD)strtoul(astrArgs[1].c_str(), NULL, 10);
  if (astrArgs.size() > 2) ra_strPass = astrArgs[2].c_str();

  if (!ed_bSelfTest) {
    CNetworkProvider np;
    np.np_Description = "TCP/IP Client";
    _pNetwork->StartProvider_t(np);
    ra_ulHost = StringToAddress(strHost);
  }
  ra_ulCode = rand()*rand();

  CRConDlg *pdlg = new CRConDlg(*this);
  pdlg->Show();
  SetTopWindow(pdlg);
  return true;
}

CRConDlg::CRConDlg(CRConApp &app) : rd_app(app), rd_tmPoll(this)
{
  EdLoadDialog(this, NULL, "IDD_RCON_DIALOG");
  rd_pctrlLog = EDCTRL(this, "IDC_LOG", wxTextCtrl);
  rd_pctrlCommand = EDCTRL(this, "IDC_COMMAND", wxTextCtrl);
  const std::vector<std::string> astrArgs = app.EdPositionals();
  rd_pctrlLog->AppendText(wxString::Format("Serious Sam RCON v1.0\nServer: %s:%u\nReady for commands...\n",
    astrArgs.empty() ? "" : astrArgs[0].c_str(), (unsigned)app.ra_uwPort));
  rd_pctrlCommand->SetFocus();

  rd_pctrlCommand->Bind(wxEVT_TEXT_ENTER, &CRConDlg::OnCommand, this);
  Bind(wxEVT_TIMER, &CRConDlg::OnPoll, this);
  // Escape minimizes, as it did; closing the window quits
  Bind(wxEVT_CHAR_HOOK, [this](wxKeyEvent &ev) {
    if (ev.GetKeyCode() == WXK_ESCAPE) Iconize(true); else ev.Skip();
  });
  Bind(wxEVT_CLOSE_WINDOW, [this](wxCloseEvent &) { Destroy(); });
  if (!app.ed_bSelfTest) rd_tmPoll.Start(10);
}

void CRConDlg::OnCommand(wxCommandEvent &)
{
  const wxString strCommand = rd_pctrlCommand->GetValue();
  rd_pctrlLog->AppendText(">" + strCommand + "\n");
  rd_pctrlCommand->Clear();

  CNetworkMessage nm(MSG_EXTRA);
  nm<<CTString(0, "rcmd %u \"%s\" %s\n", rd_app.ra_ulCode, (const char *)rd_app.ra_strPass,
               (const char *)EdCT(strCommand));
  _pNetwork->SendBroadcast(nm, rd_app.ra_ulHost, rd_app.ra_uwPort);
  _cmiComm.Client_Update();
}

// the log lines the server sent back for our code
void CRConDlg::OnPoll(wxTimerEvent &)
{
  FOREVER {
    CNetworkMessage nmReceived;
    _cmiComm.Client_Update();
    ULONG ulFrom;
    UWORD uwPort;
    if (!_pNetwork->ReceiveBroadcast(nmReceived, ulFrom, uwPort)) break;
    if (nmReceived.GetType() != MSG_EXTRA) continue;
    CTString strMsg;
    nmReceived>>strMsg;
    if (!strMsg.RemovePrefix("log ")) continue;
    ULONG ulCode;
    INDEX iLine;
    char strLine[256];
    strLine[0] = 0;
    strMsg.ScanF("%u %d %255[^\n]", &ulCode, &iLine, strLine);
    if (ulCode != rd_app.ra_ulCode) continue;
    rd_pctrlLog->AppendText(EdWx(strLine) + "\n");
  }
}
