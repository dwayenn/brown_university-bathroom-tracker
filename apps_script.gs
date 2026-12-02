// Google Apps Script that sits on top of the sheet and works as a tiny API.
// Deploy as a web app with access set to Anyone.

const SHEET_NAME = "rooms";

// this runs every time someone visits the URL
function doGet(e) {
  const sheet = SpreadsheetApp.getActiveSpreadsheet().getSheetByName(SHEET_NAME);

  // if the URL has ?room=room1&status=OCCUPIED, update that room
  if (e.parameter.room && e.parameter.status) {
    const rooms = sheet.getRange("A2:A").getValues();
    for (let i = 0; i < rooms.length; i++) {
      if (rooms[i][0] == e.parameter.room) {
        sheet.getRange(i + 2, 3).setValue(e.parameter.status); // column C
        sheet.getRange(i + 2, 4).setValue(new Date());         // column D
      }
    }
  }

  // read every room and send it back as JSON
  const rows = sheet.getDataRange().getValues();
  rows.shift(); // drop the header row
  const data = rows
    .filter(r => r[0] !== "")
    .map(r => ({ room: r[0], crit_dist: r[1], status: r[2], last_updated: r[3] }));

  return ContentService
    .createTextOutput(JSON.stringify(data))
    .setMimeType(ContentService.MimeType.JSON);
}
