using System;
using System.Collections;
using System.Web.UI;
using System.Web.UI.WebControls;
using System.Storage;
using Longblog;

public class DefaultPage : Page
{
    protected Literal BlogTitle;
    protected Literal BlogDescription;
    protected Repeater Entries;
    protected Repeater Comments;

    protected void Page_Load(object sender, EventArgs e)
    {
        using (ItemContext ic = ItemContext.Open())
        {
            ic.UseRelationshipDataModel = true;

            foreach (Blog b in Blog.FindAll(ic, "Title = 'Longblog'"))
            {
                BlogTitle.Text = Server.HtmlEncode(b.Title.Value);
                BlogDescription.Text = Server.HtmlEncode(b.Description.Value);
                break;
            }

            ArrayList entries = new ArrayList();
            foreach (Entry en in Entry.GetSearcher(ic).FindAll(new SortOption("Published", SortOrder.Descending)))
                entries.Add(en);
            Entries.DataSource = entries;

            ArrayList comments = new ArrayList();
            foreach (Comment c in Comment.FindAll(ic))
                comments.Add(c);
            Comments.DataSource = comments;

            DataBind();
        }
    }

    static bool ForSubscribers(Entry en)
    {
        return en.Audience.HasValue && en.Audience.Value == "subscribers";
    }

    // A subscriber-only entry shows its title here and nothing else; the reader agent shows the rest.
    // A longblog: link starts an agent on the reader's own machine (see palladium\LINK.BAT).
    protected string BodyHtml(Entry en)
    {
        if (ForSubscribers(en))
            return "<span class=\"subscribers\">For subscribers only. <a href=\"longblog:read\">Open the Longblog reader</a> to read it, or <a href=\"longblog:stream\">stream it</a>.</span>";
        return Server.HtmlEncode(en.Body.Value);
    }

    protected string AttestedMark(Comment c)
    {
        if (!c.Agent.HasValue) return "";
        return "<span class=\"attested\" title=\"agent " + Server.HtmlEncode(c.Agent.Value) + "\">(attested)</span>";
    }

    protected string ImageTag(Entry en)
    {
        if (ForSubscribers(en)) return "";
        foreach (Link link in en.Image)
            return "<img class=\"image\" src=\"Image.ashx?image=" + link.Name.Value + "\" />";
        return "";
    }
}
