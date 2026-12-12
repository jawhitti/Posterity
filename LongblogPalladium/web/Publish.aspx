<%@ Page Language="C#" Src="Publish.aspx.cs" Inherits="PublishPage" %>
<%@ OutputCache Location="None" %>
<html>
<head>
<title>Publish - Longblog</title>
<style>
body { font-family: Verdana, sans-serif; font-size: 12px; margin: 0; }
#banner { background: #336699; color: #fff; padding: 16px 24px; }
#banner h1 { margin: 0; font-size: 24px; }
form { padding: 16px 24px; }
</style>
</head>
<body>
<div id="banner"><h1>Publish a new entry</h1></div>
<form runat="server">
  <p>Title<br /><asp:TextBox id="EntryTitle" runat="server" Columns="60" /></p>
  <p>Entry<br /><asp:TextBox id="EntryBody" runat="server" TextMode="MultiLine" Columns="60" Rows="10" /></p>
  <p>Image<br /><asp:FileUpload id="EntryImage" runat="server" /></p>
  <p><asp:CheckBox id="SubscribersOnly" runat="server" Text="For subscribers only" /></p>
  <p><asp:Button id="PublishButton" runat="server" Text="Publish" OnClick="Publish_Click" />
     &nbsp; <a href="Default.aspx">Cancel</a></p>
</form>
</body>
</html>
