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

    protected string ImageTag(Entry en)
    {
        foreach (Link link in en.Image)
            return "<img class=\"image\" src=\"Image.ashx?image=" + link.Name.Value + "\" />";
        return "";
    }
}
