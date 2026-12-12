<%@ Page Language="C#" Src="Default.aspx.cs" Inherits="DefaultPage" %>
<%@ OutputCache Location="None" %>
<%@ Import Namespace="Longblog" %>
<html>
<head>
<title>Longblog</title>
<style>
body { font-family: Verdana, sans-serif; font-size: 12px; background: #fff; margin: 0; }
#banner { background: #336699; color: #fff; padding: 16px 24px; }
#banner h1 { margin: 0; font-size: 24px; }
#main { float: left; width: 560px; padding: 8px 24px; }
#side { margin-left: 620px; padding: 8px 16px; border-left: 1px dotted #999; }
.date { font-weight: bold; color: #666; border-bottom: 1px solid #ccc; margin-top: 16px; }
.title { font-size: 14px; font-weight: bold; color: #336699; margin: 6px 0; }
.image { display: block; margin-top: 8px; max-width: 540px; }
.subscribers { color: #666; font-style: italic; }
.attested { color: #393; }
.foot { clear: both; color: #999; padding: 16px 24px; font-size: 10px; }
</style>
</head>
<body>
<div id="banner">
  <h1><asp:Literal id="BlogTitle" runat="server">Longblog</asp:Literal></h1>
  <asp:Literal id="BlogDescription" runat="server" />
</div>
<div id="main">
  <asp:Repeater id="Entries" runat="server">
    <ItemTemplate>
      <div class="date"><%# ((Entry)Container.DataItem).Published.Value.ToString("dddd, MMMM d, yyyy") %></div>
      <div class="title"><%# Server.HtmlEncode(((Entry)Container.DataItem).Title.Value) %></div>
      <div><%# BodyHtml((Entry)Container.DataItem) %></div>
      <%# ImageTag((Entry)Container.DataItem) %>
    </ItemTemplate>
  </asp:Repeater>
</div>
<div id="side">
  <p><a href="Publish.aspx">Publish a new entry</a></p>
  <p><b>Recent comments</b></p>
  <p><a href="Comment.aspx">Add a comment</a>
  <br /><a href="longblog:comment">Add an attested comment</a></p>
  <asp:Repeater id="Comments" runat="server">
    <ItemTemplate>
      <p><%# Server.HtmlEncode(((Comment)Container.DataItem).Body.Value) %>
      <br />&mdash; <%# Server.HtmlEncode(((Comment)Container.DataItem).Author.Value) %>
      <%# AttestedMark((Comment)Container.DataItem) %></p>
    </ItemTemplate>
  </asp:Repeater>
</div>
<div class="foot">Longblog: stored in WinFS, served by ASP.NET, Longhorn build 4051</div>
</body>
</html>
