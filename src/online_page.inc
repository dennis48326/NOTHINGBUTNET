// The launcher's ONLINE page (launcher.cpp): who the player is on the server that takes Xbox Live's place (live.inc).

struct Online {
  std::string asked;  // the server ld_... was last asked about
} g_o;

// The Discord account, which is the only way in. True = signed in.
bool server_account(NbaSettings& s, float label) {
  char name[16] = "", why[256] = "";
  const std::string server = s.online_server;
  if (server != g_o.asked) {
    g_o.asked = server;
    ld_ask(server.c_str());
  }
  const LdState st = ld_state();
  ld_explain(why, sizeof why);
  if (st == LD_LINKED) ld_name(name, sizeof name);
  if ((st == LD_LINKED || st == LD_UNLINKED || st == LD_NAMES) && std::strcmp(s.discord_name, name)) {
    std::snprintf(s.discord_name, sizeof s.discord_name, "%s", name);
    nba_settings_save(&s);
  }
  ImGui::AlignTextToFramePadding();
  ImGui::TextColored(kGrey, "Discord");
  ImGui::SameLine(label);
  const auto again = [&](const char* text) { if (ImGui::Button(text)) ld_ask(server.c_str()); ImGui::SameLine(0, 24 * g_s); };
  switch (st) {
    case LD_ASKING: ImGui::TextColored(kGreyDim, "Asking the server..."); break;
    case LD_NAMES:
      again("  TRY AGAIN  ");
      ImGui::TextColored(kGold, "The server has its Discord sign-in switched off");
      break;
    case LD_UNLINKED:
      if (ImGui::Button("  SIGN IN WITH DISCORD  ")) { nba_settings_save(&s); ld_link(server.c_str()); }
      ImGui::SameLine(0, 24 * g_s);
      ImGui::TextColored(why[0] ? kGold : kGreyDim, "%s", why[0] ? why : "Once on this PC. It opens your browser.");
      break;
    case LD_BROWSER:
      if (ImGui::Button("  CANCEL  ")) { ld_ask(server.c_str()); break; }
      ImGui::SameLine();
      if (ImGui::Button("  OPEN THE PAGE AGAIN  ")) ld_open_browser();
      ImGui::SameLine(0, 24 * g_s);
      ImGui::TextColored(kGold, "Go on in your browser");
      break;
    case LD_LINKING: ImGui::TextColored(kGreyDim, "The server asks Discord..."); break;
    case LD_LINKED:
      ImGui::TextColored(kOk, "Signed in as %s", name);
      ImGui::SameLine(0, 24 * g_s);
      if (ImGui::Button("  SIGN OUT  ")) ld_unlink(server.c_str());
      break;
    case LD_FAILED:
      again("  TRY AGAIN  ");
      ImGui::TextColored(kGold, "%s", why);
      break;
    default: again("  CHECK  "); ImGui::NewLine(); break;
  }
  return st == LD_LINKED;
}

void page_online(Launcher& l) {
  NbaSettings& s = *l.s;
  const float label = 130 * g_s;
  heading("XBOX LIVE");
  if (server_account(s, label)) {
    ImGui::SetCursorPosX(ImGui::GetCursorPosX() + label);
    ImGui::TextColored(kGold, "TIP OFF, then Xbox Live in the main menu");
  }
  ImGui::Dummy(ImVec2(1, 10 * g_s));
  note("Your account is the same as in ESPN NFL 2K5 and NHL 2K5: sign in with the same Discord account, and your name and friends are "
       "there too. A match needs the same version of this port and the same game files on both sides.");
}
