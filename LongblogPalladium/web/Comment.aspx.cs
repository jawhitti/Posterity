using System;
using System.Web.UI;
using System.Web.UI.WebControls;
using System.Storage;
using Longblog;

// The ordinary comment form: anything that can send a form can post here, so the
// comment is saved with no Agent and the blog shows it without the attested mark.
public class CommentPage : Page
{
    protected TextBox CommentAuthor;
    protected TextBox CommentBody;

    protected void Post_Click(object sender, EventArgs e)
    {
        using (ItemContext ic = ItemContext.Open())
        {
            ic.UseRelationshipDataModel = true;

            Folder home = Folder.GetRootFolder(ic).GetOneMemberWithName("LongblogWeb") as Folder;
            Comment comment = new Comment(home, "comment-" + DateTime.Now.Ticks);
            comment.Author = CommentAuthor.Text;
            comment.Body = CommentBody.Text;
            comment.Posted = DateTime.Now;
            ic.Update();
        }
        Response.Redirect("Default.aspx");
    }
}
