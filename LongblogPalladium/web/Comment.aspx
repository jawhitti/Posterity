<%@ Page Language="C#" Src="Comment.aspx.cs" Inherits="CommentPage" %>
<%@ OutputCache Location="None" %>
<html>
<head>
<title>Comment - Longblog</title>
<style>
body { font-family: Verdana, sans-serif; font-size: 12px; margin: 0; }
#banner { background: #336699; color: #fff; padding: 16px 24px; }
#banner h1 { margin: 0; font-size: 24px; }
form { padding: 16px 24px; }
</style>
</head>
<body>
<div id="banner"><h1>Add a comment</h1></div>
<form runat="server">
  <p>Your name<br /><asp:TextBox id="CommentAuthor" runat="server" Columns="40" /></p>
  <p>Comment<br /><asp:TextBox id="CommentBody" runat="server" TextMode="MultiLine" Columns="60" Rows="6" /></p>
  <p><asp:Button id="PostButton" runat="server" Text="Post comment" OnClick="Post_Click" />
     &nbsp; <a href="Default.aspx">Cancel</a></p>
</form>
</body>
</html>
